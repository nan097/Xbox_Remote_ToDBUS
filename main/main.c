#include "esp_err.h"
#include "bridge_app.h"

void app_main(void)
{
    ESP_ERROR_CHECK(bridge_app_start());
}
