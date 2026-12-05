#include "xusb/xusb_host.h"
#include "xusb/xusb_descriptors.h"
#include "xusb_config.h"
#include "xusb_host_internal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_intr_alloc.h"
#include "esp_timer.h"
#include "usb/usb_host.h"

static const char *TAG = "xusb";

/* 所有可变驱动状态均由同一个 USB 客户端任务独占。 */
static xusb_driver_t s_driver;
static bool s_started;
static esp_err_t s_host_install_result;
static bool submit_in(xusb_driver_t *d);

static void set_link(xusb_driver_t *d, bool linked)
{
    if (d->linked == linked) { return; }
    d->linked = linked;
    d->callbacks.on_link(linked, d->callbacks.context);
}
static void request_close(xusb_driver_t *d)
{
    d->closing = true;
    set_link(d, false);
}
static void client_event(const usb_host_client_event_msg_t *event, void *arg)
{
    xusb_driver_t *d = arg;
    if (event->event == USB_HOST_CLIENT_EVENT_NEW_DEV) {
        const uint8_t address = event->new_dev.address;
        if (address > 0 && address < 128) { d->candidates[address] = true; }
    } else if (event->event == USB_HOST_CLIENT_EVENT_DEV_GONE &&
               event->dev_gone.dev_hdl == d->device) {
        d->gone = true;
        d->candidates[d->address] = false;
        ESP_LOGW(TAG, "USB Host reported device gone (address=%u)", d->address);
        d->closing = true;
        set_link(d, false);
    }
}
static void transfer_done(usb_transfer_t *transfer)
{
    xusb_driver_t *d = transfer->context;
    d->in_flight = false;
    if (d->closing) { return; }
    if (transfer->status != USB_TRANSFER_STATUS_COMPLETED) {
        ESP_LOGW(TAG, "Interrupt transfer failed: status=%d", transfer->status);
        request_close(d);
        return;
    }
    if (transfer->actual_num_bytes > 0 &&
        transfer->actual_num_bytes <= (int)transfer->data_buffer_size) {
        d->callbacks.on_report(transfer->data_buffer,
                              (size_t)transfer->actual_num_bytes, d->callbacks.context);
    }
    /* 与乐鑫 HID Host 的 in_xfer_done 相同，在完成回调内立即续接，
       保持中断 IN 队列连续；USB 调度仍由端点 bInterval 控制。 */
    if (!d->closing) { submit_in(d); }
}
static bool submit_in(xusb_driver_t *d)
{
    const esp_err_t err = usb_host_transfer_submit(d->transfer);
    if (err == ESP_OK) { d->in_flight = true; return true; }
    ESP_LOGW(TAG, "Submit IN failed: %s", esp_err_to_name(err));
    request_close(d);
    return false;
}
static void open_candidate(xusb_driver_t *d, uint8_t address)
{
    usb_device_handle_t device;
    esp_err_t err = usb_host_device_open(d->client, address, &device);
    if (err != ESP_OK) { return; }
    const usb_device_desc_t *desc;
    const usb_config_desc_t *config;
    err = usb_host_get_device_descriptor(device, &desc);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "USB device address=%u VID=%04X PID=%04X", address,
                 desc->idVendor, desc->idProduct);
    }
    if (err != ESP_OK || desc->idVendor != XUSB_VID || desc->idProduct != XUSB_PID) {
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Ignoring USB %04x:%04x", desc->idVendor, desc->idProduct);
        }
        usb_host_device_close(d->client, device);
        return;
    }
    xusb_endpoint_info_t endpoints;
    err = usb_host_get_active_config_descriptor(device, &config);
    if (err != ESP_OK || !xusb_find_endpoints((const uint8_t *)config, config->wTotalLength, &endpoints)) {
        ESP_LOGW(TAG, "045e:028e does not expose the expected XUSB interface/IN endpoint");
        usb_host_device_close(d->client, device);
        return;
    }
    d->device = device;
    d->address = address;
    d->gone = false;
    d->closing = false;
    d->flushed = false;
    err = usb_host_interface_claim(d->client, device, XUSB_INTERFACE, 0);
    if (err != ESP_OK) { request_close(d); return; }
    d->claimed = true;
    err = usb_host_transfer_alloc(endpoints.packet_size, 0, &d->transfer);
    if (err != ESP_OK) { request_close(d); return; }
    d->transfer->device_handle = device;
    d->transfer->bEndpointAddress = XUSB_EP_IN;
    d->transfer->num_bytes = endpoints.packet_size;
    d->transfer->callback = transfer_done;
    d->transfer->context = d;
    /* USB 主机按描述符的 bInterval 调度，而不是靠任务延时轮询。
       请求长度为最大包长 64 字节，实际接收 20 字节标准报告或 32 字节沙漠狐扩展报告。 */
    if (submit_in(d)) {
        ESP_LOGI(TAG, "045e:028e ready: IF0 IN81 MPS=%u interval=%u ms OUT02=%s",
                 endpoints.packet_size, endpoints.interval_ms,
                 endpoints.has_out_endpoint ? "present" : "absent");
        set_link(d, true);
    }
}
static void close_device(xusb_driver_t *d)
{
    /* 清理顺序：停止端点、冲刷传输、等待回调、释放接口、关闭设备、释放传输。
       即使在等待中断输入时拔出设备，也不能提前释放仍在传输中的对象。 */
    if (d->claimed && !d->flushed) {
        const esp_err_t halt = usb_host_endpoint_halt(d->device, XUSB_EP_IN);
        const esp_err_t flush = usb_host_endpoint_flush(d->device, XUSB_EP_IN);
        if (halt != ESP_OK && halt != ESP_ERR_INVALID_STATE) {
            ESP_LOGW(TAG, "Endpoint halt: %s", esp_err_to_name(halt));
        }
        if (flush != ESP_OK && flush != ESP_ERR_INVALID_STATE) {
            ESP_LOGW(TAG, "Endpoint flush: %s", esp_err_to_name(flush));
        }
        d->flushed = flush == ESP_OK || !d->in_flight;
    }
    if (d->in_flight) { return; }
    if (d->claimed) {
        const esp_err_t err = usb_host_interface_release(d->client, d->device, XUSB_INTERFACE);
        if (err != ESP_OK) { return; }
        d->claimed = false;
    }
    if (usb_host_device_close(d->client, d->device) != ESP_OK) { return; }
    if (d->transfer) {
        ESP_ERROR_CHECK(usb_host_transfer_free(d->transfer));
        d->transfer = NULL;
    }
    /* 出错会话必须重新枚举；重新打开缓存句柄不会恢复默认端点状态。 */
    d->candidates[d->address] = false;
    d->device = NULL;
    d->address = 0;
    d->closing = false;
    d->flushed = false;
    d->next_scan_us = esp_timer_get_time() + 1000000;
    /* 与持续收包成功的最小程序一致，只等待新的枚举事件。
       不在启动断开或端点故障时立即切断 VBUS，避免中断接收器自身重连。 */
}
static void client_task(void *arg)
{
    xusb_driver_t *d = arg;
    /* 客户端先于主机事件任务注册；启动时排队的新设备事件，
       与全部客户端接口调用一样，都在此任务中处理。 */
    while (true) {
        const esp_err_t err = usb_host_client_handle_events(d->client, pdMS_TO_TICKS(5) + 1);
        if (err != ESP_OK && err != ESP_ERR_TIMEOUT) {
            ESP_LOGE(TAG, "Client events: %s", esp_err_to_name(err));
            if (d->device) { request_close(d); }
            vTaskDelay(pdMS_TO_TICKS(20) + 1);
        }
        if (d->device && d->closing) {
            close_device(d);
        } else if (d->device && !d->in_flight) {
            submit_in(d);
        } else if (!d->device && esp_timer_get_time() >= d->next_scan_us) {
            for (unsigned i = 1; i < 128 && !d->device; ++i) {
                if (d->candidates[i]) {
                    d->candidates[i] = false;
                    open_candidate(d, (uint8_t)i);
                }
            }
        }
    }
}
static void daemon_task(void *arg)
{
    /* 对齐官方示例：在固定核心的主机任务中安装 USB，
       让中断分配与主机事件处理保持在同一核心。 */
    const usb_host_config_t host = {
        .skip_phy_setup = false,
        .intr_flags = ESP_INTR_FLAG_LOWMED,
        .peripheral_map = BIT0,
    };
    s_host_install_result = usb_host_install(&host);
    xTaskNotifyGive((TaskHandle_t)arg);
    if (s_host_install_result != ESP_OK) {
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "USB Host installed: core=0 peripheral=0x1 (official example settings)");
    while (true) {
        uint32_t flags;
        const esp_err_t err = usb_host_lib_handle_events(portMAX_DELAY, &flags);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Host events: %s", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(20) + 1);
        }
    }
}
esp_err_t xusb_host_start(const xusb_host_callbacks_t *callbacks)
{
    if (!callbacks || !callbacks->on_report || !callbacks->on_link) { return ESP_ERR_INVALID_ARG; }
    if (s_started) { return ESP_ERR_INVALID_STATE; }
    TaskHandle_t daemon_handle;
    s_host_install_result = ESP_FAIL;
    if (xTaskCreatePinnedToCore(daemon_task, "usb_daemon", 4096,
                               xTaskGetCurrentTaskHandle(), 2, &daemon_handle, 0) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    /* 安装完成后才注册客户端，调用方之后才允许打开板上 VBUS。 */
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    esp_err_t err = s_host_install_result;
    if (err != ESP_OK) { return err; }
    s_driver.callbacks = *callbacks;
    const usb_host_client_config_t client = {
        .is_synchronous = false, .max_num_event_msg = 10,
        .async = {.client_event_callback = client_event, .callback_arg = &s_driver},
    };
    err = usb_host_client_register(&client, &s_driver.client);
    if (err != ESP_OK) {
        vTaskDelete(daemon_handle);
        usb_host_uninstall();
        return err;
    }
    TaskHandle_t client_handle;
    if (xTaskCreatePinnedToCore(client_task, "xusb_client", 6144, &s_driver,
                               3, &client_handle, 0) != pdPASS) {
        usb_host_client_deregister(s_driver.client);
        vTaskDelete(daemon_handle);
        usb_host_uninstall();
        return ESP_ERR_NO_MEM;
    }
    s_started = true;
    return ESP_OK;
}
