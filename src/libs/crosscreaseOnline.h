#ifndef KYTY_LIBS_CROSSCREASE_ONLINE_H_
#define KYTY_LIBS_CROSSCREASE_ONLINE_H_

// CrossCrease online support.
//
// Self-contained so it can be carried into another KytyPS5-based emulator (for example a Faceoff
// fork) by copying crosscreaseOnline.{h,cpp} and the small, marked hooks in network.cpp and
// libNet.cpp. Everything is off unless CROSSCREASE_ONLINE_CONFIG names a JSON file; see
// docs/online/README.md for the format.

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace Libs::CrossCreaseOnline {

enum class HostResult {
	NotHandled, // not configured: resolve normally
	Mapped,     // replaced by the configured IPv4 address
	Blocked,    // not listed and unlisted hosts are blocked: report "no such host"
};

bool Enabled();

// `addr` receives the IPv4 address in network byte order.
// Faceoff: also Blocked when CROSSCREASE_ONLINE_CONFIG is set but can't be used, and for EA/PSN
// names that no mapping covers (they never reach the system resolver).
HostResult ResolveHost(const char* hostname, uint32_t* addr);

// The per-instance IPv4 address (network byte order) that this player binds and advertises, or 0.
uint32_t LocalAddress();
// TCP port to connect to instead of `port` (host byte order) for an address (network byte order)
// that "hosts" maps to: "port_map": {"443": 10443} lets a CrossCrease server that shares its
// machine with a web server take the game's TLS port 443 on another port. Other addresses and
// unlisted ports are returned unchanged.
uint16_t RemapPort(uint32_t addr, uint16_t port);
std::string LocalAddressString();

// Identity presented to the game in place of a PlayStation Network account.
std::string OnlineId(const std::string& fallback);
uint64_t    AccountId(uint64_t fallback);

// Fills a sceNpAuth authorization code (up to `size` bytes, NUL-terminated). Returns false when no
// sign-in token is configured.
bool AuthorizationCode(const char* scope, char* out, size_t size, int* issuer_id);

// sceHttp requests. The PS5 system HTTP library performs TLS itself, so the emulator cannot pass
// the game's HTTPS through to a server as-is. Requests whose host is mapped by "hosts" are sent
// instead to the CrossCrease server's HTTP gateway ("http_gateway": "address:port"), with the
// original scheme, host and port in X-CrossCrease-* headers.
enum class HttpRoute {
	NotHandled, // no gateway configured or host not mapped: keep the emulator's default behaviour
	Gateway,
	Blocked, // host is not mapped and unlisted hosts are blocked
};

struct HttpExchange {
	// Request
	std::string                                      method;
	std::string                                      url; // absolute: scheme://host[:port]/path
	std::vector<std::pair<std::string, std::string>> headers;
	std::string                                      body;
	uint64_t                                         diagnostic_request_id = 0;
	uint32_t                                         connect_timeout_ms = 10000;
	uint32_t                                         recv_timeout_ms    = 30000;
	// Response
	enum class Error { None, Connect, Io, BadResponse };
	Error       error  = Error::None;
	int         status = 0;
	std::string response_headers; // status line and header lines, CRLF-terminated, final CRLF
	std::string response_body;
};

HttpRoute HttpRouteFor(const std::string& url);
// True when an HTTP gateway is configured (PSN WebAPI requests always go there).
bool HttpGatewayConfigured();
// Blocking; call from a worker thread.
void HttpPerform(HttpExchange* exchange);

// Research trace (crosscrease-online.log): DNS names, connections and auth requests.
void Trace(const char* format, ...);
void TraceSockaddr(const char* what, int guest_socket, const void* host_sockaddr);
// The first reads and writes of each stream socket: sizes, TLS record types and plain TLS alert codes, never
// content. They show whether the server or the game ends a TLS connection. result < 0: error is the guest error.
void TraceConnected(int guest_socket);
void TraceIo(bool send, int guest_socket, const void* data, int64_t result, int error, bool peek);
void TraceClosed(int guest_socket);
// Records the first calls of each HLE function (library::module::function) in the trace.
void TraceCall(const char* library, const char* module, const char* function);

struct NetworkDiagnosticEvent {
	const char* layer = "guest";
	const char* api   = "";
	const char* phase = "event";
	uint64_t    call_id = 0;
	int         socket = -1;
	int         family = -1;
	int         type = -1;
	int         protocol = -1;
	int         local_port = -1;
	int         peer_port = -1;
	int         virtual_port = -1;
	int         option_level = -1;
	int         option_name = -1;
	int         option_length = -1;
	int64_t     result = 0;
	int         guest_error = 0;
	int         host_error = 0;
	uint64_t    bytes = 0;
	uint64_t    duration_us = 0;
	uint32_t    events = 0;
	uint32_t    session_tag = 0;
	uint32_t    peer_tag = 0;
	uint32_t    request_tag = 0;
};

bool     NetworkDiagnosticsEnabled();
uint64_t TraceNetworkEvent(const NetworkDiagnosticEvent& event);
uint32_t RedactNetworkIdentifier(const char* category, const std::string& value);
uint64_t NextNetworkDiagnosticCallId();
uint64_t CurrentNetworkDiagnosticCallId();
uint64_t SetCurrentNetworkDiagnosticCallId(uint64_t call_id);

} // namespace Libs::CrossCreaseOnline

// Adds the call trace to PRINT_NAME in the files that implement network and NP functions.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CROSSCREASE_PRINT_NAME()                                                                   \
	do {                                                                                           \
		::Libs::CrossCreaseOnline::TraceCall(g_library, g_module, __func__);                       \
		if (PRINT_NAME_ENABLED) {                                                                  \
			::Libs::PrintName(g_library, g_module, __func__);                                      \
		}                                                                                          \
	} while (false)

#endif /* KYTY_LIBS_CROSSCREASE_ONLINE_H_ */
