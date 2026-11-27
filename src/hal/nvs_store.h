#pragma once

#include <esp_err.h>

#include "clarity/core/key_value_store.h"

namespace clarity::hal
{
/// What NvsStore::Begin() did, so the caller can log or report it
struct NvsInitResult
{
    esp_err_t error = ESP_OK; ///< final result of nvs_flash_init()
    bool erased = false;      ///< the partition was erased to recover (all stored settings are gone)
};

/// KeyValueStore on the ESP32 NVS partition (Preferences). Each call opens and closes its namespace,
/// so the store holds no state and nothing stays open between calls.
///
/// Entry types match what the old StorageProvider wrote: int as i32, bool as u8, float as a 4 byte
/// blob, string as str. A read of another type than was written fails (H-05).
class NvsStore final : public core::KeyValueStore
{
  public:
    /// Initialises the NVS partition. Erases it only on ESP_ERR_NVS_NO_FREE_PAGES or
    /// ESP_ERR_NVS_NEW_VERSION_FOUND, and logs loudly when it does (H-05). Call once, before any other
    /// NvsStore call. On failure the store still works but every read fails and every write returns false.
    static NvsInitResult Begin();

    bool GetString(const char *ns, const char *key, char *out, size_t capacity) const override;
    bool PutString(const char *ns, const char *key, const char *value) override;

    bool GetInt32(const char *ns, const char *key, int32_t &out) const override;
    bool PutInt32(const char *ns, const char *key, int32_t value) override;

    bool GetBool(const char *ns, const char *key, bool &out) const override;
    bool PutBool(const char *ns, const char *key, bool value) override;

    bool GetFloat(const char *ns, const char *key, float &out) const override;
    bool PutFloat(const char *ns, const char *key, float value) override;

    bool Remove(const char *ns, const char *key) override;
};
} // namespace clarity::hal
