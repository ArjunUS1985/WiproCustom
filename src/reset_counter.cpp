#include "reset_counter.h"
#include <Flash.h>

bool ResetCounter::checkAndIncrement() {
    CounterData data;
    uint32_t count = 0;

    // Read existing counter, if valid
    if (Flash.getSize() >= FLASH_OFFSET + sizeof(data)) {
        if (Flash.readBlock(FLASH_OFFSET, (uint8_t*)&data, sizeof(data))) {
            if (data.magic == COUNTER_MAGIC) {
                count = data.count;
            }
        }
    }

    count++;
    Serial.printf("ResetCounter: boot %u / %u\n", count, RESET_THRESHOLD);

    // Write incremented counter
    CounterData newData;
    newData.magic = COUNTER_MAGIC;
    newData.count = count;

    if (Flash.getSize() >= FLASH_OFFSET + sizeof(newData)) {
        Flash.eraseSector(FLASH_OFFSET);
        Flash.writeBlock(FLASH_OFFSET, (const uint8_t*)&newData, sizeof(newData));
    }

    return (count >= RESET_THRESHOLD);
}

void ResetCounter::clear() {
    CounterData data;
    data.magic = COUNTER_MAGIC;
    data.count = 0;

    Serial.println(F("ResetCounter: Cleared"));
    if (Flash.getSize() >= FLASH_OFFSET + sizeof(data)) {
        Flash.eraseSector(FLASH_OFFSET);
        Flash.writeBlock(FLASH_OFFSET, (const uint8_t*)&data, sizeof(data));
    }
}
