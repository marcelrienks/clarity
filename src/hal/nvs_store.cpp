#include "nvs_store.h"

#include <Arduino.h>
#include <Preferences.h>
#include <nvs_flash.h>

#include <cstring>

namespace clarity::hal
{
namespace
{
constexpr const char *TAG_FMT = "[NvsStore] ";

bool ValidNames(const char *ns, const char *key)
{
    return ns != nullptr && key != nullptr && core::FitsKeyLimit(ns) && core::FitsKeyLimit(key);
}

/// Opens one namespace for the duration of a call
class Session
{
  public:
    Session(const char *ns, bool read_only) : open_(prefs_.begin(ns, read_only))
    {
    }
    ~Session()
    {
        if (open_)
        {
            prefs_.end();
        }
    }
    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;

    bool Open() const
    {
        return open_;
    }
    Preferences &Prefs()
    {
        return prefs_;
    }

  private:
    Preferences prefs_;
    bool open_;
};
} // namespace

NvsInitResult NvsStore::Begin()
{
    NvsInitResult result;
    result.error = nvs_flash_init();
    if (result.error == ESP_ERR_NVS_NO_FREE_PAGES || result.error == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        log_e("%sNVS partition unusable (%s): ERASING ALL STORED SETTINGS", TAG_FMT, esp_err_to_name(result.error));
        const esp_err_t erase_err = nvs_flash_erase();
        if (erase_err != ESP_OK)
        {
            log_e("%snvs_flash_erase failed: %s", TAG_FMT, esp_err_to_name(erase_err));
            result.error = erase_err;
            return result;
        }
        result.erased = true;
        result.error = nvs_flash_init();
    }
    if (result.error != ESP_OK)
    {
        log_e("%snvs_flash_init failed: %s", TAG_FMT, esp_err_to_name(result.error));
    }
    return result;
}

bool NvsStore::GetString(const char *ns, const char *key, char *out, size_t capacity) const
{
    if (!ValidNames(ns, key) || out == nullptr || capacity == 0)
    {
        return false;
    }
    Session s(ns, true);
    if (!s.Open() || s.Prefs().getType(key) != PT_STR)
    {
        return false;
    }
    // getStringLength excludes the terminator
    const size_t length = s.Prefs().getStringLength(key);
    if (length + 1 > capacity)
    {
        return false;
    }
    if (length == 0)
    {
        out[0] = '\0';
        return true;
    }
    return s.Prefs().getString(key, out, capacity) == length;
}

bool NvsStore::PutString(const char *ns, const char *key, const char *value)
{
    if (!ValidNames(ns, key) || value == nullptr)
    {
        return false;
    }
    Session s(ns, false);
    // putString returns the length written; 0 for an empty string is a valid success
    return s.Open() && (s.Prefs().putString(key, value) == std::strlen(value));
}

bool NvsStore::GetInt32(const char *ns, const char *key, int32_t &out) const
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, true);
    if (!s.Open() || s.Prefs().getType(key) != PT_I32)
    {
        return false;
    }
    out = s.Prefs().getInt(key, 0);
    return true;
}

bool NvsStore::PutInt32(const char *ns, const char *key, int32_t value)
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, false);
    return s.Open() && s.Prefs().putInt(key, value) == sizeof(int32_t);
}

bool NvsStore::GetBool(const char *ns, const char *key, bool &out) const
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, true);
    if (!s.Open() || s.Prefs().getType(key) != PT_U8)
    {
        return false;
    }
    out = s.Prefs().getBool(key, false);
    return true;
}

bool NvsStore::PutBool(const char *ns, const char *key, bool value)
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, false);
    return s.Open() && s.Prefs().putBool(key, value) == sizeof(uint8_t);
}

bool NvsStore::GetFloat(const char *ns, const char *key, float &out) const
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, true);
    if (!s.Open() || s.Prefs().getType(key) != PT_BLOB || s.Prefs().getBytesLength(key) != sizeof(float))
    {
        return false;
    }
    float value = 0.0f;
    if (s.Prefs().getBytes(key, &value, sizeof(float)) != sizeof(float))
    {
        return false;
    }
    out = value;
    return true;
}

bool NvsStore::PutFloat(const char *ns, const char *key, float value)
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, false);
    return s.Open() && s.Prefs().putFloat(key, value) == sizeof(float);
}

bool NvsStore::Remove(const char *ns, const char *key)
{
    if (!ValidNames(ns, key))
    {
        return false;
    }
    Session s(ns, false);
    return s.Open() && s.Prefs().isKey(key) && s.Prefs().remove(key);
}
} // namespace clarity::hal
