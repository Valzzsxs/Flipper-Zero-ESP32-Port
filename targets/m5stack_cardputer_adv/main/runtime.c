// Furi hooks for this single-UI-task profile. Public FreeRTOS APIs avoid
// depending on queue internals or starting the full event-loop service.
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <esp_rom_sys.h>
#include <esp_log.h>
#include <furi.h>

struct FuriMutex {
    SemaphoreHandle_t handle;
    bool recursive;
};

FuriMutex* furi_mutex_alloc(FuriMutexType type) {
    FuriMutex* mutex = calloc(1, sizeof(*mutex));
    furi_check(mutex);
    mutex->recursive = type == FuriMutexTypeRecursive;
    mutex->handle = mutex->recursive ? xSemaphoreCreateRecursiveMutex() : xSemaphoreCreateMutex();
    furi_check(mutex->handle);
    return mutex;
}

void furi_mutex_free(FuriMutex* mutex) {
    vSemaphoreDelete(mutex->handle);
    free(mutex);
}

FuriStatus furi_mutex_acquire(FuriMutex* mutex, uint32_t ticks) {
    BaseType_t ok = mutex->recursive ? xSemaphoreTakeRecursive(mutex->handle, ticks) :
                                      xSemaphoreTake(mutex->handle, ticks);
    return ok == pdTRUE ? FuriStatusOk : (ticks ? FuriStatusErrorTimeout : FuriStatusErrorResource);
}

FuriStatus furi_mutex_release(FuriMutex* mutex) {
    BaseType_t ok = mutex->recursive ? xSemaphoreGiveRecursive(mutex->handle) :
                                      xSemaphoreGive(mutex->handle);
    return ok == pdTRUE ? FuriStatusOk : FuriStatusErrorResource;
}

bool furi_kernel_is_irq_or_masked(void) {
    return FURI_IS_ISR();
}

uint32_t furi_kernel_get_tick_frequency(void) {
    return configTICK_RATE_HZ;
}

void furi_delay_ms(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void furi_delay_us(uint32_t us) {
    esp_rom_delay_us(us);
}

FURI_NORETURN void __furi_crash_implementation(const char* message) {
    if(message == (const char*)__FURI_CHECK_MESSAGE_FLAG) message = "check failed";
    if(message == (const char*)__FURI_ASSERT_MESSAGE_FLAG) message = "assertion failed";
    ESP_LOGE("Furi", "%s", message ? message : "fatal error");
    abort();
}
