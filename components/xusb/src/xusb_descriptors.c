#include "xusb/xusb_descriptors.h"

bool xusb_find_endpoints(const uint8_t *config, size_t size, xusb_endpoint_info_t *out)
{
    if (!config || !out || size < 9 || config[0] < 9 || config[1] != 2) { return false; }
    const size_t total = config[2] | ((size_t)config[3] << 8);
    if (total > size || total < config[0]) { return false; }
    xusb_endpoint_info_t result = {0};
    bool matching = false, found = false;
    for (size_t offset = 0; offset < total;) {
        if (total - offset < 2) { return false; }
        const uint8_t *d = config + offset;
        const size_t len = d[0];
        if (len < 2 || len > total - offset) { return false; }
        if (d[1] == 4) {
            if (len < 9) { return false; }
            matching = d[2] == 0 && d[3] == 0 && d[4] >= 1 &&
                       d[5] == 0xff && d[6] == 0x5d && d[7] == 1;
        } else if (d[1] == 5) {
            if (len < 7) { return false; }
            if (matching && d[2] == 0x81) {
                if (found || (d[3] & 3) != 3 || d[4] != 64 || d[5] != 0 || d[6] == 0) {
                    return false;
                }
                result.packet_size = 64;
                result.interval_ms = d[6];
                found = true;
            } else if (matching && d[2] == 0x02 && (d[3] & 3) == 3) {
                result.has_out_endpoint = true;
            }
        }
        offset += len;
    }
    if (!found) { return false; }
    *out = result;
    return true;
}
