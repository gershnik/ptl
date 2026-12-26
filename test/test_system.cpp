// Copyright (c) 2023, Eugene Gershnik
// SPDX-License-Identifier: BSD-3-Clause

#include <ptl/system.h>

#include <limits.h>
#include <string.h>

#include "common.h"

using namespace ptl;

#ifndef _WIN32

TEST_SUITE("system") {

TEST_CASE( "sysconf" ) {

    auto res = ptl::systemConfig(_SC_OPEN_MAX);
    REQUIRE(res);
    CHECK(*res >= _POSIX_OPEN_MAX);

#if !defined(__ANDROID__) || (defined(__ANDROID__) && __ANDROID_API__ >= 28)
    CHECK_THROWS_MATCHES(ptl::systemConfig(32765), std::errc::invalid_argument);
#endif
}

#if !defined(__EMSCRIPTEN__)

TEST_CASE( "gethostname" ) {

    auto hostname = shell({"hostname"});


    auto len = size_t(ptl::systemConfig(_SC_HOST_NAME_MAX).value_or(_POSIX_HOST_NAME_MAX));

    std::string str(1, 'A');
    std::error_code ec;
    ptl::getHostName(str, ec);
    CHECK((errorEquals(ec, std::errc::filename_too_long) || 
            errorEquals(ec, std::errc::not_enough_memory) || 
            str[str.size() - 1] == 0));
    
    str.resize(3, 'A');
    ptl::getHostName(str, ec);
    CHECK((errorEquals(ec, std::errc::filename_too_long) || 
            errorEquals(ec, std::errc::not_enough_memory) || 
            str[str.size() - 1] == 0));

    if (len > 65546)
        len = 1024;
    str.resize(len + 1);
    ptl::getHostName(str, ec);
    CHECK(!ec);
    str.resize(strlen(str.c_str()));
    CHECK(str == hostname);
}

TEST_CASE( "resource limits" ) {

    const auto original = getResourceLimit(RLIMIT_NOFILE);
    REQUIRE(original.rlim_cur > 64);

    //limits are process-wide so restore them even if a check below fails
    struct Restore {
        const rlimit & limit;
        ~Restore() {
            std::error_code ec;
            setResourceLimit(RLIMIT_NOFILE, limit, ec);
        }
    } restore{original};

    //only touch the soft limit, lowering the hard one is irreversible
    auto changed = original;
    changed.rlim_cur = 64;
    setResourceLimit(RLIMIT_NOFILE, changed);

    auto res = getResourceLimit(RLIMIT_NOFILE);
    CHECK(res.rlim_cur == 64);
    CHECK(res.rlim_max == original.rlim_max);

    //pre-existing error must be cleared on success
    std::error_code ec = std::make_error_code(std::errc::io_error);
    changed.rlim_cur = 63;
    setResourceLimit(RLIMIT_NOFILE, changed, ec);
    CHECK(!ec);

    ec = std::make_error_code(std::errc::io_error);
    res = getResourceLimit(RLIMIT_NOFILE, ec);
    CHECK(!ec);
    CHECK(res.rlim_cur == 63);
    CHECK(res.rlim_max == original.rlim_max);
}

TEST_CASE( "resource limits errors" ) {

    constexpr int invalidResource = 12345;

    CHECK_THROWS_MATCHES(getResourceLimit(invalidResource), std::errc::invalid_argument);
    std::error_code ec;
    getResourceLimit(invalidResource, ec);
    CHECK(errorEquals(ec, std::errc::invalid_argument));

    rlimit limit = {};
    limit.rlim_cur = 1;
    limit.rlim_max = 2;
    CHECK_THROWS_MATCHES(setResourceLimit(invalidResource, limit), std::errc::invalid_argument);
    ec.clear();
    setResourceLimit(invalidResource, limit, ec);
    CHECK(errorEquals(ec, std::errc::invalid_argument));

    //soft limit above the hard one
    limit.rlim_cur = 2;
    limit.rlim_max = 1;
    CHECK_THROWS_MATCHES(setResourceLimit(RLIMIT_NOFILE, limit), std::errc::invalid_argument);
    ec.clear();
    setResourceLimit(RLIMIT_NOFILE, limit, ec);
    CHECK(errorEquals(ec, std::errc::invalid_argument));
}

#endif

}

#endif