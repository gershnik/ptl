// Copyright (c) 2023, Eugene Gershnik
// SPDX-License-Identifier: BSD-3-Clause

#include <ptl/socket.h>

#include "common.h"
#include <string.h>

#include <thread>

using namespace ptl;

#if !defined(__EMSCRIPTEN__)

TEST_SUITE("socket") {

TEST_CASE( "socket creation" ) {

    auto sock = createSocket(PF_INET, SOCK_STREAM, 0);
    CHECK(sock);

    try {
        sock = createSocket(PF_UNIX, SOCK_DGRAM, 0);
        CHECK(sock);
    } catch(std::system_error & ex) {
        ptl::errorEquals(ex.code(), std::errc::address_family_not_supported);
    }
}

TEST_CASE( "socket options" ) {

    auto sock = createSocket(PF_INET, SOCK_STREAM, 0);
    REQUIRE(sock);

    #ifndef __linux__
    {
        INFO("SockOptDebug");
        setSocketOption(sock, SockOptDebug, true);
        CHECK(getSocketOption(sock, SockOptDebug));
    }
    #endif

    {
        INFO("SockOptBroadcast");
        std::error_code ec;
        setSocketOption(sock, SockOptBroadcast, true, ec);
        if (ec)
            CHECK(errorEquals(ec, std::errc::no_protocol_option));
        else
            CHECK(getSocketOption(sock, SockOptBroadcast));
    }

    {
        INFO("SockOptReuseAddr");
        setSocketOption(sock, SockOptReuseAddr, true);
        CHECK(getSocketOption(sock, SockOptReuseAddr));
    }

    {
        INFO("SockOptKeepAlive");
        setSocketOption(sock, SockOptKeepAlive, true);
        CHECK(getSocketOption(sock, SockOptKeepAlive));
    }

    #ifndef __HAIKU__
    {
        INFO("SockOptLinger");
        ::linger linger;
        linger.l_onoff = 1;
        linger.l_linger = 3;
        setSocketOption(sock, SockOptLinger, linger);
        ::linger lingerOut{};
        getSocketOption(sock, SockOptLinger, lingerOut);
        CHECK(lingerOut.l_onoff != 0);
        CHECK(linger.l_linger == lingerOut.l_linger);
    }
    #endif
}

TEST_CASE( "byte sized socket options" ) {
    {
        auto sock = createSocket(PF_INET, SOCK_DGRAM, 0);
        REQUIRE(sock);

        #ifdef IP_MULTICAST_LOOP
        {
            INFO("SockOptIPv4MulticastLoop");
            setSocketOption(sock, SockOptIPv4MulticastLoop, true);
            CHECK(getSocketOption(sock, SockOptIPv4MulticastLoop) == true);
        }
        #endif
    }
    {
        auto sock = createSocket(PF_INET6, SOCK_DGRAM, 0);
        REQUIRE(sock);

        #if defined(IPV6_MULTICAST_LOOP) && !defined(__HAIKU__)
        {
            INFO("SockOptIPv6MulticastLoop");
            setSocketOption(sock, SockOptIPv6MulticastLoop, true);
            CHECK(getSocketOption(sock, SockOptIPv6MulticastLoop) == true);
        }
        #endif
    }
}

TEST_CASE( "read-write" ) {

    auto recvSock = createSocket(PF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = 0;
    addr.sin_addr.s_addr = htonl(0x7F000001);
    ptl::socklen_t addrLen = sizeof(addr);

    bindSocket(recvSock, reinterpret_cast<sockaddr *>(&addr), addrLen);
    getSocketName(recvSock, reinterpret_cast<sockaddr *>(&addr), &addrLen);
    REQUIRE(addrLen == sizeof(addr));
    REQUIRE(addr.sin_port != 0);
    
    auto sendSock = createSocket(PF_INET, SOCK_DGRAM, 0);

    std::thread sender([&](){
        std::error_code ec;
        auto sent = sendSocket(sendSock, "hello", 6, 0, reinterpret_cast<sockaddr *>(&addr), addrLen, ec);
        CHECK(!ec);
        CHECK(sent == 6);
    });
    
    char buf[6];
    auto received = receiveSocket(recvSock, buf, sizeof(buf), 0);
    CHECK(received == 6);
    CHECK(memcmp(buf, "hello", 6) == 0);
    sender.join();
}

TEST_CASE( "listen-connect-accept-shutdown" ) {

    auto server = createSocket(PF_INET, SOCK_STREAM, 0);
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = 0;
    addr.sin_addr.s_addr = htonl(0x7F000001);
    ptl::socklen_t addrLen = sizeof(addr);

    bindSocket(server, reinterpret_cast<sockaddr *>(&addr), addrLen);
    getSocketName(server, reinterpret_cast<sockaddr *>(&addr), &addrLen);
    REQUIRE(addrLen == sizeof(addr));
    REQUIRE(addr.sin_port != 0);

    listenSocket(server, 2);

    auto client = createSocket(PF_INET, SOCK_STREAM, 0);
    //pre-existing error must be cleared on success
    std::error_code ec = std::make_error_code(std::errc::invalid_argument);
    connectSocket(client, reinterpret_cast<sockaddr *>(&addr), addrLen, ec);
    REQUIRE(!ec);

    sockaddr_in peer = {};
    ptl::socklen_t peerLen = sizeof(peer);
    auto accepted = acceptSocket(server, reinterpret_cast<sockaddr *>(&peer), &peerLen);
    REQUIRE(accepted);

    sockaddr_in clientAddr = {};
    ptl::socklen_t clientAddrLen = sizeof(clientAddr);
    getSocketName(client, reinterpret_cast<sockaddr *>(&clientAddr), &clientAddrLen);
    CHECK(peerLen == clientAddrLen);
    CHECK(peer.sin_port == clientAddr.sin_port);
    CHECK(peer.sin_addr.s_addr == clientAddr.sin_addr.s_addr);

    auto sent = sendSocket(client, "hello", 5, 0);
    CHECK(sent == 5);

    char buf[5];
    auto received = receiveSocket(accepted, buf, sizeof(buf), MSG_WAITALL);
    CHECK(received == 5);
    CHECK(memcmp(buf, "hello", 5) == 0);

    //peer must see end of stream after shutdown, but can still send
    shutdownSocket(client, Shutdown::Write);
    CHECK(receiveSocket(accepted, buf, sizeof(buf), 0) == 0);
    CHECK(sendSocket(accepted, "world", 5, 0) == 5);
    CHECK(receiveSocket(client, buf, sizeof(buf), MSG_WAITALL) == 5);
    CHECK(memcmp(buf, "world", 5) == 0);

    //accept without peer address
    auto client2 = createSocket(PF_INET, SOCK_STREAM, 0);
    connectSocket(client2, reinterpret_cast<sockaddr *>(&addr), addrLen);
    CHECK(acceptSocket(server));

    //nobody is listening on the port once the server is closed
    server.close();

    auto refused = createSocket(PF_INET, SOCK_STREAM, 0);
    CHECK_THROWS_MATCHES(connectSocket(refused, reinterpret_cast<sockaddr *>(&addr), addrLen), 
                         std::errc::connection_refused);

    refused = createSocket(PF_INET, SOCK_STREAM, 0);
    connectSocket(refused, reinterpret_cast<sockaddr *>(&addr), addrLen, ec);
    CHECK(errorEquals(ec, std::errc::connection_refused));
}

#ifndef _WIN32

TEST_CASE( "listen-accept-shutdown errors" ) {

    auto [readEnd, writeEnd] = Pipe::create();

    CHECK_THROWS_MATCHES(listenSocket(readEnd, 1), std::errc::not_a_socket);
    CHECK_THROWS_MATCHES(acceptSocket(readEnd), std::errc::not_a_socket);
    CHECK_THROWS_MATCHES(shutdownSocket(readEnd, Shutdown::Both), std::errc::not_a_socket);

    std::error_code ec;
    listenSocket(readEnd, 1, ec);
    CHECK(errorEquals(ec, std::errc::not_a_socket));
    ec.clear();
    CHECK(!acceptSocket(readEnd, ec));
    CHECK(errorEquals(ec, std::errc::not_a_socket));
    ec.clear();
    CHECK(!acceptSocket(readEnd, nullptr, nullptr, ec));
    CHECK(errorEquals(ec, std::errc::not_a_socket));
    ec.clear();
    shutdownSocket(readEnd, Shutdown::Both, ec);
    CHECK(errorEquals(ec, std::errc::not_a_socket));
}

#endif

TEST_CASE("low-level socket options") {
    auto sock = createSocket(PF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setSocketOption(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    int out = 0;
    ptl::socklen_t len = sizeof(out);
    getSocketOption(sock, SOL_SOCKET, SO_REUSEADDR, &out, &len);
    CHECK(out != 0);
    CHECK(len == sizeof(out));
}

#ifndef _WIN32

TEST_CASE("connected socket send/recv") {
    int rawPair[2];
    REQUIRE(::socketpair(AF_UNIX, SOCK_STREAM, 0, rawPair) == 0);
    FileDescriptor a(rawPair[0]), b(rawPair[1]);
    
    auto sent = sendSocket(a, "hello", 5, 0);
    CHECK(sent == 5);
    
    char buf[5];
    auto received = receiveSocket(b, buf, sizeof(buf), 0);
    CHECK(received == 5);
    CHECK(memcmp(buf, "hello", 5) == 0);
}

#endif

}

#endif 
