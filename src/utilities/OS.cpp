#include "OS.h"

#include "StringUtil.h"

#include <cstdlib>
#ifdef _WIN32
#include <Windows.h>
#endif

namespace OS {
    std::optional<std::string> getenv(const std::string& varname) {
#ifdef _WIN32
        // GetEnvironmentVariable is used here, as getenv/wgetenv wont return back any variables
        // potentially set previously with SetEnvironmentVariable
        const auto var_name = dutil::utf8_to_wstring(varname);
        const auto var_size = ::GetEnvironmentVariableW(var_name.data(), NULL, 0);
        if (!var_size)
            return {};

        std::wstring var_val;
        var_val.resize(var_size);

        // var_size includes null terminator, but second call returns size without null terminator
        // Currently only checks size once, if env variable was resized larger somehow, just fail
        const auto check = ::GetEnvironmentVariableW(var_name.data(), var_val.data(), var_val.size());
        if (!check || check >= var_size)
            return {};

        var_val.resize(check);
        return { dutil::wstring_to_utf8(var_val) };
#else
        const char* tmp = std::getenv(varname.data());
        if (tmp)
            return tmp;
        else
            return {};
#endif
    }

    void setenv(const std::string& var, const std::string& val) {
#ifdef _WIN32
        SetEnvironmentVariable(dutil::utf8_to_wstring(var).data(), dutil::utf8_to_wstring(val).data());
#else
        ::setenv(var.data(), val.data(), 1);
#endif
    }
}