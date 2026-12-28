#include "NativeDevTools.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

namespace ndt {

using namespace sym;

namespace {

#if defined(CloverNT_SYSTEM_WINDOWS)
    struct UvBuf {
        unsigned long len;
        char*         base;
    };
#else
    struct UvBuf {
        char*       base;
        std::size_t len;
    };
#endif

    using UvDefaultLoopFn = void*();
    using UvSizeFn        = std::size_t(int);
    using UvTcpInitFn     = int(void*, void*);
    using UvTcpNodelayFn  = int(void*, int);
    using UvIp4AddrFn     = int(const char*, int, void*);
    using UvTcpBindFn     = int(void*, const void*, unsigned int);
    using UvGetsocknameFn = int(const void*, void*, int*);
    using UvConnectCb     = void(void*, int);
    using UvListenFn      = int(void*, int, UvConnectCb*);
    using UvAcceptFn      = int(void*, void*);
    using UvAllocCb       = void(void*, std::size_t, UvBuf*);
    using UvReadCb        = void(void*, std::ptrdiff_t, const UvBuf*);
    using UvReadStartFn   = int(void*, UvAllocCb*, UvReadCb*);
    using UvReadStopFn    = int(void*);
    using UvWriteCb       = void(void*, int);
    using UvWriteFn       = int(void*, void*, const UvBuf*, unsigned int, UvWriteCb*);
    using UvCloseCb       = void(void*);
    using UvCloseFn       = void(void*, UvCloseCb*);
    using UvIsClosingFn   = int(const void*);

    constexpr int         kUvTcpHandleType = 12;
    constexpr int         kUvWriteReqType  = 3;
    constexpr std::size_t kMaxHttpHdrBytes = 32 * 1024;
    constexpr std::size_t kMaxWsFrameBytes = 64 * 1024 * 1024; // 64 MiB cap

    struct LibuvApi {
        UvDefaultLoopFn* defaultLoop{};
        UvSizeFn*        handleSize{};
        UvSizeFn*        reqSize{};
        UvTcpInitFn*     tcpInit{};
        UvTcpNodelayFn*  tcpNodelay{};
        UvIp4AddrFn*     ip4Addr{};
        UvTcpBindFn*     tcpBind{};
        UvGetsocknameFn* tcpGetsockname{};
        UvListenFn*      listen{};
        UvAcceptFn*      accept{};
        UvReadStartFn*   readStart{};
        UvReadStopFn*    readStop{};
        UvWriteFn*       write{};
        UvCloseFn*       close{};
        UvIsClosingFn*   isClosing{};

        bool complete() const {
            return defaultLoop && tcpInit && ip4Addr && tcpBind && tcpGetsockname && listen && accept && readStart &&
                   readStop && write && close && isClosing;
        }
    };

    std::uint32_t rotl32(std::uint32_t v, unsigned int n) {
        return (v << n) | (v >> (32u - n));
    }

    std::array<std::uint8_t, 20> sha1(std::string_view input) {
        std::uint32_t h0 = 0x67452301u;
        std::uint32_t h1 = 0xEFCDAB89u;
        std::uint32_t h2 = 0x98BADCFEu;
        std::uint32_t h3 = 0x10325476u;
        std::uint32_t h4 = 0xC3D2E1F0u;

        std::vector<std::uint8_t> msg(input.begin(), input.end());
        const std::uint64_t       bitLen = static_cast<std::uint64_t>(msg.size()) * 8u;
        msg.push_back(0x80u);
        while ((msg.size() % 64u) != 56u)
            msg.push_back(0x00u);
        for (int i = 7; i >= 0; --i)
            msg.push_back(static_cast<std::uint8_t>((bitLen >> (i * 8)) & 0xFFu));

        for (std::size_t off = 0; off < msg.size(); off += 64u) {
            std::uint32_t w[80];
            for (int i = 0; i < 16; ++i) {
                const std::size_t p = off + static_cast<std::size_t>(i) * 4u;
                w[i] = (static_cast<std::uint32_t>(msg[p]) << 24) | (static_cast<std::uint32_t>(msg[p + 1]) << 16) |
                       (static_cast<std::uint32_t>(msg[p + 2]) << 8) | static_cast<std::uint32_t>(msg[p + 3]);
            }
            for (int i = 16; i < 80; ++i)
                w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1u);

            std::uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
            for (int i = 0; i < 80; ++i) {
                std::uint32_t f = 0, k = 0;
                if (i < 20) {
                    f = (b & c) | ((~b) & d);
                    k = 0x5A827999u;
                } else if (i < 40) {
                    f = b ^ c ^ d;
                    k = 0x6ED9EBA1u;
                } else if (i < 60) {
                    f = (b & c) | (b & d) | (c & d);
                    k = 0x8F1BBCDCu;
                } else {
                    f = b ^ c ^ d;
                    k = 0xCA62C1D6u;
                }
                const std::uint32_t tmp = rotl32(a, 5u) + f + e + k + w[i];
                e                       = d;
                d                       = c;
                c                       = rotl32(b, 30u);
                b                       = a;
                a                       = tmp;
            }
            h0 += a;
            h1 += b;
            h2 += c;
            h3 += d;
            h4 += e;
        }

        std::array<std::uint8_t, 20> out{};
        const std::uint32_t          hs[5] = {h0, h1, h2, h3, h4};
        for (int i = 0; i < 5; ++i) {
            out[i * 4 + 0] = static_cast<std::uint8_t>((hs[i] >> 24) & 0xFFu);
            out[i * 4 + 1] = static_cast<std::uint8_t>((hs[i] >> 16) & 0xFFu);
            out[i * 4 + 2] = static_cast<std::uint8_t>((hs[i] >> 8) & 0xFFu);
            out[i * 4 + 3] = static_cast<std::uint8_t>(hs[i] & 0xFFu);
        }
        return out;
    }

    std::string base64Encode(const std::uint8_t* data, std::size_t len) {
        static constexpr char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string           out;
        out.reserve(((len + 2u) / 3u) * 4u);
        for (std::size_t i = 0; i < len; i += 3u) {
            const std::uint32_t b0 = data[i];
            const std::uint32_t b1 = (i + 1u < len) ? data[i + 1u] : 0u;
            const std::uint32_t b2 = (i + 2u < len) ? data[i + 2u] : 0u;
            const std::uint32_t v  = (b0 << 16) | (b1 << 8) | b2;
            out.push_back(kB64[(v >> 18) & 0x3Fu]);
            out.push_back(kB64[(v >> 12) & 0x3Fu]);
            out.push_back((i + 1u < len) ? kB64[(v >> 6) & 0x3Fu] : '=');
            out.push_back((i + 2u < len) ? kB64[v & 0x3Fu] : '=');
        }
        return out;
    }

    std::string computeWsAccept(std::string_view key) {
        std::string combined(key);
        combined += "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
        const auto digest = sha1(combined);
        return base64Encode(digest.data(), digest.size());
    }

    std::string trimAscii(std::string_view s) {
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n'))
            s.remove_prefix(1);
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n'))
            s.remove_suffix(1);
        return std::string(s);
    }

    std::string toLowerAscii(std::string_view s) {
        std::string out(s);
        for (char& c: out)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    }

    bool iequals(std::string_view a, std::string_view b) {
        if (a.size() != b.size())
            return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                return false;
        return true;
    }

    std::string randomUuid() {
        std::random_device rd;
        std::uint32_t      w[4] = {rd(), rd(), rd(), rd()};
        auto*              b    = reinterpret_cast<std::uint8_t*>(w);
        b[6]                    = static_cast<std::uint8_t>((b[6] & 0x0Fu) | 0x40u);
        b[8]                    = static_cast<std::uint8_t>((b[8] & 0x3Fu) | 0x80u);
        return std::format(
                "{:02x}{:02x}{:02x}{:02x}-{:02x}{:02x}-{:02x}{:02x}-{:02x}{:02x}-{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}",
                b[0],
                b[1],
                b[2],
                b[3],
                b[4],
                b[5],
                b[6],
                b[7],
                b[8],
                b[9],
                b[10],
                b[11],
                b[12],
                b[13],
                b[14],
                b[15]);
    }

    std::string encodeWsFrame(std::uint8_t opcode, std::string_view payload) {
        std::string frame;
        const auto  len = payload.size();
        frame.reserve(10u + len);
        frame.push_back(static_cast<char>(0x80u | (opcode & 0x0Fu))); // FIN=1
        if (len < 126u) {
            frame.push_back(static_cast<char>(len));
        } else if (len <= 0xFFFFu) {
            frame.push_back(static_cast<char>(126u));
            frame.push_back(static_cast<char>((len >> 8) & 0xFFu));
            frame.push_back(static_cast<char>(len & 0xFFu));
        } else {
            frame.push_back(static_cast<char>(127u));
            const std::uint64_t u64 = len;
            for (int i = 7; i >= 0; --i)
                frame.push_back(static_cast<char>((u64 >> (i * 8)) & 0xFFu));
        }
        frame.append(payload.data(), payload.size());
        return frame;
    }

    std::string_view mimeTypeForPath(std::string_view path) {
        if (path.ends_with(".html"))
            return "text/html; charset=UTF-8";
        if (path.ends_with(".js") || path.ends_with(".mjs"))
            return "text/javascript; charset=UTF-8";
        if (path.ends_with(".css"))
            return "text/css; charset=UTF-8";
        if (path.ends_with(".json") || path.ends_with(".map"))
            return "application/json; charset=UTF-8";
        if (path.ends_with(".svg"))
            return "image/svg+xml";
        if (path.ends_with(".png"))
            return "image/png";
        if (path.ends_with(".avif"))
            return "image/avif";
        if (path.ends_with(".webp"))
            return "image/webp";
        if (path.ends_with(".woff2"))
            return "font/woff2";
        if (path.ends_with(".wasm"))
            return "application/wasm";
        return "application/octet-stream";
    }

    std::string htmlEscape(std::string_view s) {
        std::string out;
        out.reserve(s.size());
        for (const char c: s) {
            switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            default:
                out.push_back(c);
                break;
            }
        }
        return out;
    }

    struct JsLitParser {
        std::string_view s;
        std::size_t      p{0};

        void ws() {
            while (p < s.size() && (s[p] == ' ' || s[p] == '\t' || s[p] == '\r' || s[p] == '\n'))
                ++p;
        }

        static void appendUtf8(std::string& out, std::uint32_t cp) {
            if (cp <= 0x7Fu) {
                out.push_back(static_cast<char>(cp));
            } else if (cp <= 0x7FFu) {
                out.push_back(static_cast<char>(0xC0u | ((cp >> 6) & 0x1Fu)));
                out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
            } else if (cp <= 0xFFFFu) {
                out.push_back(static_cast<char>(0xE0u | ((cp >> 12) & 0x0Fu)));
                out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
            } else {
                out.push_back(static_cast<char>(0xF0u | ((cp >> 18) & 0x07u)));
                out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
            }
        }

        static unsigned hexVal(char c) {
            if (c >= '0' && c <= '9')
                return static_cast<unsigned>(c - '0');
            if (c >= 'a' && c <= 'f')
                return static_cast<unsigned>(c - 'a' + 10);
            if (c >= 'A' && c <= 'F')
                return static_cast<unsigned>(c - 'A' + 10);
            return 0u;
        }

        bool parseStr(std::string& out) {
            out.clear();
            if (p >= s.size() || (s[p] != '"' && s[p] != '\''))
                return false;
            const char q = s[p++];
            while (p < s.size()) {
                const char c = s[p++];
                if (c == q)
                    return true;
                if (c == '\\') {
                    if (p >= s.size())
                        return false;
                    const char esc = s[p++];
                    switch (esc) {
                    case 'n':
                        out.push_back('\n');
                        break;
                    case 'r':
                        out.push_back('\r');
                        break;
                    case 't':
                        out.push_back('\t');
                        break;
                    case 'b':
                        out.push_back('\b');
                        break;
                    case 'f':
                        out.push_back('\f');
                        break;
                    case 'x':
                        if (p + 2 > s.size())
                            return false;
                        appendUtf8(out, (hexVal(s[p]) << 4) | hexVal(s[p + 1]));
                        p += 2;
                        break;
                    case 'u':
                        if (p + 4 > s.size())
                            return false;
                        appendUtf8(out,
                                   (hexVal(s[p]) << 12) | (hexVal(s[p + 1]) << 8) | (hexVal(s[p + 2]) << 4) |
                                           hexVal(s[p + 3]));
                        p += 4;
                        break;
                    default:
                        out.push_back(esc);
                        break;
                    }
                } else {
                    out.push_back(c);
                }
            }
            return false;
        }

        std::string parseIdent() {
            const std::size_t start = p;
            while (p < s.size() && (std::isalnum(static_cast<unsigned char>(s[p])) || s[p] == '_' || s[p] == '$'))
                ++p;
            return std::string(s.substr(start, p - start));
        }

        bool parseVal(nlohmann::json& out) {
            ws();
            if (p >= s.size())
                return false;
            const char c = s[p];
            if (c == '"' || c == '\'') {
                std::string str;
                if (!parseStr(str))
                    return false;
                out = std::move(str);
                return true;
            }
            if (c == '[') {
                ++p;
                out = nlohmann::json::array();
                ws();
                if (p < s.size() && s[p] == ']') {
                    ++p;
                    return true;
                }
                while (p < s.size()) {
                    nlohmann::json elem;
                    if (!parseVal(elem))
                        return false;
                    out.push_back(std::move(elem));
                    ws();
                    if (p < s.size() && s[p] == ',') {
                        ++p;
                        ws();
                        if (p < s.size() && s[p] == ']') {
                            ++p;
                            return true;
                        }
                    } else if (p < s.size() && s[p] == ']') {
                        ++p;
                        return true;
                    } else {
                        return false;
                    }
                }
                return false;
            }
            if (c == '{') {
                ++p;
                out = nlohmann::json::object();
                ws();
                if (p < s.size() && s[p] == '}') {
                    ++p;
                    return true;
                }
                while (p < s.size()) {
                    ws();
                    std::string key;
                    if (p < s.size() && (s[p] == '"' || s[p] == '\'')) {
                        if (!parseStr(key))
                            return false;
                    } else {
                        key = parseIdent();
                        if (key.empty())
                            return false;
                    }
                    ws();
                    if (p >= s.size() || s[p] != ':')
                        return false;
                    ++p;
                    nlohmann::json val;
                    if (!parseVal(val))
                        return false;
                    out[std::move(key)] = std::move(val);
                    ws();
                    if (p < s.size() && s[p] == ',') {
                        ++p;
                        ws();
                        if (p < s.size() && s[p] == '}') {
                            ++p;
                            return true;
                        }
                    } else if (p < s.size() && s[p] == '}') {
                        ++p;
                        return true;
                    } else {
                        return false;
                    }
                }
                return false;
            }
            if (c == '!') {
                if (p + 1 >= s.size())
                    return false;
                out = (s[p + 1] == '0');
                p += 2;
                return true;
            }
            if (std::isdigit(static_cast<unsigned char>(c)) || c == '-') {
                const std::size_t start = p++;
                while (p < s.size() && (std::isdigit(static_cast<unsigned char>(s[p])) || s[p] == '.' || s[p] == 'e' ||
                                        s[p] == 'E' || s[p] == '+' || s[p] == '-'))
                    ++p;
                const std::string num(s.substr(start, p - start));
                out = (num.find_first_of(".eE") != std::string::npos)
                              ? nlohmann::json(std::strtod(num.c_str(), nullptr))
                              : nlohmann::json(std::strtoll(num.c_str(), nullptr, 10));
                return true;
            }
            const std::string ident = parseIdent();
            if (ident == "null") {
                out = nullptr;
                return true;
            }
            if (ident == "true") {
                out = true;
                return true;
            }
            if (ident == "false") {
                out = false;
                return true;
            }
            if (ident == "void") {
                nlohmann::json dummy;
                if (!parseVal(dummy))
                    return false;
                out = nullptr;
                return true;
            }
            return false;
        }
    };

    nlohmann::json convertCdpParamSpec(const nlohmann::json& spec, std::string_view curDomain) {
        nlohmann::json p = nlohmann::json::object();
        if (spec.contains("name") && spec["name"].is_string())
            p["name"] = spec["name"];
        const std::string type =
                (spec.contains("type") && spec["type"].is_string()) ? spec["type"].get<std::string>() : "any";
        std::string ref;
        if (spec.contains("typeRef") && spec["typeRef"].is_string()) {
            ref                       = spec["typeRef"].get<std::string>();
            const std::string domPref = std::string(curDomain) + ".";
            if (ref.starts_with(domPref))
                ref.erase(0, domPref.size());
        }
        if (!ref.empty()) {
            if (type == "array") {
                p["type"]  = "array";
                p["items"] = {{"$ref", ref}};
            } else {
                p["$ref"] = ref;
            }
        } else {
            p["type"] = type;
            if (type == "array")
                p["items"] = {{"type", "any"}};
        }
        if (spec.contains("optional") && spec["optional"].is_boolean() && spec["optional"].get<bool>())
            p["optional"] = true;
        if (spec.contains("description") && spec["description"].is_string() &&
            !spec["description"].get_ref<const std::string&>().empty())
            p["description"] = spec["description"];
        return p;
    }

    std::string buildProtocolJsonFromFrontendJs(std::string_view js, std::string_view protoVer) {
        std::string major = "1", minor = "3";
        if (const auto dot = protoVer.find('.'); dot != std::string_view::npos) {
            major = std::string(protoVer.substr(0, dot));
            minor = std::string(protoVer.substr(dot + 1));
        }
        nlohmann::json root = {
                {"version", {{"major", major}, {"minor", minor}}},
                {"domains", nlohmann::json::array()},
        };

        constexpr std::string_view kMarker = "function(e){e.register";
        const auto                 start   = js.find(kMarker);
        if (start == std::string_view::npos)
            return root.dump();

        JsLitParser                        parser{js, start + std::string_view("function(e){").size()};
        std::vector<std::string>           domainOrder;
        std::map<std::string, std::size_t> domainIdx;

        auto getDomain = [&](const std::string& dom) -> nlohmann::json& {
            auto it = domainIdx.find(dom);
            if (it == domainIdx.end()) {
                const std::size_t idx = domainOrder.size();
                domainOrder.push_back(dom);
                domainIdx.emplace(dom, idx);
                root["domains"].push_back({
                        {"domain", dom},
                        {"types", nlohmann::json::array()},
                        {"commands", nlohmann::json::array()},
                        {"events", nlohmann::json::array()},
                });
                return root["domains"][idx];
            }
            return root["domains"][it->second];
        };

        while (parser.p < js.size()) {
            parser.ws();
            if (parser.p >= js.size() || js[parser.p] == '}')
                break;
            if (!js.substr(parser.p).starts_with("e.register"))
                break;
            parser.p += 2;
            const std::string fn = parser.parseIdent();
            if (parser.p >= js.size() || js[parser.p] != '(')
                break;
            ++parser.p;
            std::vector<nlohmann::json> args;
            bool                        okArgs = true;
            while (parser.p < js.size()) {
                nlohmann::json arg;
                if (!parser.parseVal(arg)) {
                    okArgs = false;
                    break;
                }
                args.push_back(std::move(arg));
                parser.ws();
                if (parser.p < js.size() && js[parser.p] == ',') {
                    ++parser.p;
                } else if (parser.p < js.size() && js[parser.p] == ')') {
                    ++parser.p;
                    break;
                } else {
                    okArgs = false;
                    break;
                }
            }
            if (!okArgs || args.empty() || !args[0].is_string())
                break;

            const std::string fullName = args[0].get<std::string>();
            if (const auto dot = fullName.find('.'); dot != std::string::npos) {
                const std::string dom    = fullName.substr(0, dot);
                const std::string member = fullName.substr(dot + 1);
                auto&             d      = getDomain(dom);

                if (fn == "registerEnum" && args.size() >= 2 && args[1].is_object()) {
                    nlohmann::json vals = nlohmann::json::array();
                    for (auto it = args[1].begin(); it != args[1].end(); ++it)
                        if (it.value().is_string())
                            vals.push_back(it.value());
                    d["types"].push_back({{"id", member}, {"type", "string"}, {"enum", std::move(vals)}});
                } else if (fn == "registerType" && args.size() >= 2 && args[1].is_array()) {
                    nlohmann::json props = nlohmann::json::array();
                    for (const auto& item: args[1])
                        if (item.is_object())
                            props.push_back(convertCdpParamSpec(item, dom));
                    d["types"].push_back({{"id", member}, {"type", "object"}, {"properties", std::move(props)}});
                } else if (fn == "registerCommand" && args.size() >= 3 && args[1].is_array() && args[2].is_array()) {
                    nlohmann::json cmd = {{"name", member}};
                    if (args.size() >= 4 && args[3].is_string() && !args[3].get_ref<const std::string&>().empty())
                        cmd["description"] = args[3];
                    if (!args[1].empty()) {
                        nlohmann::json params = nlohmann::json::array();
                        for (const auto& item: args[1])
                            if (item.is_object())
                                params.push_back(convertCdpParamSpec(item, dom));
                        cmd["parameters"] = std::move(params);
                    }
                    if (!args[2].empty()) {
                        nlohmann::json rets = nlohmann::json::array();
                        for (const auto& r: args[2])
                            if (r.is_string())
                                rets.push_back({{"name", r}, {"type", "any"}});
                        cmd["returns"] = std::move(rets);
                    }
                    d["commands"].push_back(std::move(cmd));
                } else if (fn == "registerEvent" && args.size() >= 2 && args[1].is_array()) {
                    nlohmann::json evt = {{"name", member}};
                    if (!args[1].empty()) {
                        nlohmann::json params = nlohmann::json::array();
                        for (const auto& p: args[1])
                            if (p.is_string())
                                params.push_back({{"name", p}, {"type", "any"}});
                        evt["parameters"] = std::move(params);
                    }
                    d["events"].push_back(std::move(evt));
                }
            }

            parser.ws();
            if (parser.p < js.size() && (js[parser.p] == ',' || js[parser.p] == ';'))
                ++parser.p;
        }
        return root.dump();
    }

} // namespace

struct NativeDevTools::RemoteServerState {
    struct Conn;

    struct WriteOp {
        std::vector<std::uint8_t> reqStorage;
        std::string               payload;
        Conn*                     conn{};
        bool                      closeAfter{};
    };

    class UvTcpServerHandle {
    public:
        UvTcpServerHandle() noexcept = default;
        ~UvTcpServerHandle() {
            reset();
        }
        UvTcpServerHandle(const UvTcpServerHandle&)            = delete;
        UvTcpServerHandle& operator=(const UvTcpServerHandle&) = delete;
        UvTcpServerHandle(UvTcpServerHandle&& o) noexcept
            : mUv(std::exchange(o.mUv, nullptr)), mHandle(std::exchange(o.mHandle, nullptr)) {}
        UvTcpServerHandle& operator=(UvTcpServerHandle&& o) noexcept {
            if (this != &o) {
                reset();
                mUv     = std::exchange(o.mUv, nullptr);
                mHandle = std::exchange(o.mHandle, nullptr);
            }
            return *this;
        }

        bool init(const LibuvApi& uvApi, void* uvLoop, std::size_t bytes, void* userData) {
            reset();
            auto h = std::make_unique<std::uint8_t[]>(bytes);
            setHandleData(h.get(), userData);
            if (uvApi.tcpInit(uvLoop, h.get()) != 0)
                return false;
            mUv     = &uvApi;
            mHandle = h.release();
            return true;
        }

        void reset() {
            auto* h = std::exchange(mHandle, nullptr);
            auto* u = std::exchange(mUv, nullptr);
            if (!h)
                return;
            setHandleData(h, nullptr);
            if (u && u->close) {
                if (!u->isClosing || !u->isClosing(h))
                    u->close(h, &onUvCloseServer);
                return;
            }
            std::unique_ptr<std::uint8_t[]> owned(h);
        }

        // Disarm without touching a torn-down uv_loop during CRT process-exit teardown.
        void abandon() noexcept {
            mUv     = nullptr;
            mHandle = nullptr;
        }

        [[nodiscard]] void* get() const noexcept {
            return mHandle;
        }
        explicit operator bool() const noexcept {
            return mHandle != nullptr;
        }

    private:
        const LibuvApi* mUv{};
        std::uint8_t*   mHandle{};
    };

    struct Conn {
        std::vector<std::uint8_t> tcpStorage;
        RemoteServerState*        srv{};
        ExternalCdpClientRef      cdpClient;
        std::string               rxBuf;
        std::string               fragBuf;
        std::uint8_t              fragOpcode{};
        bool                      upgraded{};
        bool                      closing{};

        void* handle() {
            return tcpStorage.data();
        }
    };

    NativeDevTools*          self{};
    LibuvApi                 uv{};
    void*                    loop{};
    std::size_t              tcpHandleBytes{512};
    std::size_t              writeReqBytes{256};
    UvTcpServerHandle        serverHandle;
    bool                     listening{};
    bool                     enabled{true};
    int                      configuredPort{9222};
    bool                     fallbackDynamicPort{true};
    int                      boundPort{0};
    std::vector<std::string> allowOrigins;
    std::string              browserGuid;
    std::string              browserProduct{"Chrome/144.0.0.0"};
    std::string              protocolVersion{"1.3"};
    std::string        userAgent{"Mozilla/5.0 AppleWebKit/537.36 (KHTML, like Gecko) Chrome/144.0.0.0 Safari/537.36"};
    std::string        v8Version{"14.4"};
    std::string        webkitVersion{"537.36"};
    std::string        cachedProtocolJson;
    std::vector<Conn*> conns;

    ~RemoteServerState() {
        shutdown();
    }

    static void setHandleData(void* h, void* p) {
        *static_cast<void**>(h) = p;
    }
    static void* getHandleData(const void* h) {
        return *static_cast<void* const*>(h);
    }

    static void onUvCloseConn(void* handle) {
        std::unique_ptr<Conn> conn(static_cast<Conn*>(getHandleData(handle)));
        if (!conn)
            return;
        if (conn->srv)
            std::erase(conn->srv->conns, conn.get());
    }

    static void onUvCloseServer(void* handle) {
        std::unique_ptr<std::uint8_t[]> owned(static_cast<std::uint8_t*>(handle));
    }

    void closeConn(Conn* conn, bool hostAlreadyClosed = false) {
        if (!conn || conn->closing)
            return;
        conn->closing = true;
        conn->cdpClient.reset(hostAlreadyClosed);
        uv.readStop(conn->handle());
        if (!uv.isClosing(conn->handle()))
            uv.close(conn->handle(), &onUvCloseConn);
    }

    static void onUvWriteDone(void* req, int /*status*/) {
        std::unique_ptr<WriteOp> op(static_cast<WriteOp*>(getHandleData(req)));
        if (!op)
            return;
        Conn*      conn        = op->conn;
        const bool shouldClose = op->closeAfter;
        op.reset();
        if (conn && shouldClose && !conn->closing)
            conn->srv->closeConn(conn);
    }

    void sendRaw(Conn* conn, std::string data, bool closeAfter = false) {
        if (!conn || conn->closing || data.empty()) {
            if (conn && closeAfter && !conn->closing)
                closeConn(conn);
            return;
        }
        auto op = std::make_unique<WriteOp>();
        op->reqStorage.assign(writeReqBytes, 0u);
        op->payload    = std::move(data);
        op->conn       = conn;
        op->closeAfter = closeAfter;
        setHandleData(op->reqStorage.data(), op.get());

        UvBuf buf{};
        buf.base = op->payload.data();
#if defined(CloverNT_SYSTEM_WINDOWS)
        buf.len = static_cast<unsigned long>(op->payload.size());
#else
        buf.len = op->payload.size();
#endif
        if (uv.write(op->reqStorage.data(), conn->handle(), &buf, 1u, &onUvWriteDone) != 0) {
            closeConn(conn);
            return;
        }
        op.release();
    }

    void sendHttp(Conn*            conn,
                  int              status,
                  std::string_view reason,
                  std::string_view contentType,
                  std::string_view body,
                  std::string_view extraHeaders = {}) {
        std::string resp = std::format("HTTP/1.1 {} {}\r\n"
                                       "Content-Type: {}\r\n"
                                       "Content-Length: {}\r\n"
                                       "Cache-Control: no-cache\r\n"
                                       "{}"
                                       "Connection: close\r\n\r\n",
                                       status,
                                       reason,
                                       contentType,
                                       body.size(),
                                       extraHeaders);
        resp.append(body.data(), body.size());
        sendRaw(conn, std::move(resp), true);
    }

    static void onWsCdpMessage(void* user, const char* data, std::size_t size) {
        auto* conn = static_cast<Conn*>(user);
        if (!conn || conn->closing || !conn->srv)
            return;
        conn->srv->sendRaw(conn, encodeWsFrame(0x01u, std::string_view(data, size)), false);
    }

    static void onWsTargetClosed(void* user) {
        auto* conn = static_cast<Conn*>(user);
        if (!conn || conn->closing || !conn->srv)
            return;
        // Release CDP client first so synchronous sendRaw failure cannot re-enter with hostAlreadyClosed=false.
        conn->cdpClient.reset(true);
        // Close frame 1001 Going Away
        const char closePayload[2] = {0x03, static_cast<char>(0xE9)};
        conn->srv->sendRaw(conn, encodeWsFrame(0x08u, std::string_view(closePayload, 2)), true);
    }

    bool isHostHeaderAllowed(std::string_view hostHdr) const {
        if (hostHdr.empty())
            return false;
        std::string_view host = hostHdr;
        if (host.starts_with('[')) {
            const auto rb = host.find(']');
            if (rb != std::string_view::npos)
                host = host.substr(0, rb + 1);
        } else if (const auto colon = host.find(':'); colon != std::string_view::npos) {
            host = host.substr(0, colon);
        }
        return iequals(host, "127.0.0.1") || iequals(host, "localhost") || iequals(host, "[::1]");
    }

    bool isOriginAllowed(std::string_view origin) const {
        if (origin.empty())
            return true; // Non-browser CLI/MCP clients (Node, Puppeteer, Playwright, curl) omit Origin
        if (origin.starts_with("devtools://") || origin.starts_with("chrome-devtools://"))
            return true;
        if (boundPort > 0) {
            if (iequals(origin, std::format("http://127.0.0.1:{}", boundPort)) ||
                iequals(origin, std::format("http://localhost:{}", boundPort)) ||
                iequals(origin, std::format("http://[::1]:{}", boundPort)))
                return true;
        }
        for (const auto& allowed: allowOrigins) {
            if (allowed == "*" || iequals(allowed, origin))
                return true;
        }
        return false;
    }

    void handleHttpRequest(Conn* conn, std::string_view rawHeaders) {
        const auto firstCrlf = rawHeaders.find("\r\n");
        if (firstCrlf == std::string_view::npos) {
            sendHttp(conn, 400, "Bad Request", "text/plain; charset=UTF-8", "Malformed HTTP request");
            return;
        }
        const std::string_view reqLine = rawHeaders.substr(0, firstCrlf);
        const auto             sp1     = reqLine.find(' ');
        const auto sp2 = (sp1 == std::string_view::npos) ? std::string_view::npos : reqLine.find(' ', sp1 + 1);
        if (sp1 == std::string_view::npos || sp2 == std::string_view::npos) {
            sendHttp(conn, 400, "Bad Request", "text/plain; charset=UTF-8", "Malformed request line");
            return;
        }
        const std::string_view method  = reqLine.substr(0, sp1);
        std::string_view       rawPath = reqLine.substr(sp1 + 1, sp2 - sp1 - 1);
        std::string_view       rawQuery;
        if (const auto q = rawPath.find('?'); q != std::string_view::npos) {
            rawQuery = rawPath.substr(q + 1);
            rawPath  = rawPath.substr(0, q);
        }

        std::string hostHdr, upgradeHdr, wsKeyHdr, originHdr;
        std::size_t pos = firstCrlf + 2;
        while (pos < rawHeaders.size()) {
            const auto eol = rawHeaders.find("\r\n", pos);
            const auto line =
                    (eol == std::string_view::npos) ? rawHeaders.substr(pos) : rawHeaders.substr(pos, eol - pos);
            if (!line.empty()) {
                if (const auto colon = line.find(':'); colon != std::string_view::npos) {
                    const std::string name = toLowerAscii(trimAscii(line.substr(0, colon)));
                    const std::string val  = trimAscii(line.substr(colon + 1));
                    if (name == "host")
                        hostHdr = val;
                    else if (name == "upgrade")
                        upgradeHdr = val;
                    else if (name == "sec-websocket-key")
                        wsKeyHdr = val;
                    else if (name == "origin")
                        originHdr = val;
                }
            }
            if (eol == std::string_view::npos)
                break;
            pos = eol + 2;
        }

        if (!isHostHeaderAllowed(hostHdr)) {
            sendHttp(conn, 403, "Forbidden", "text/plain; charset=UTF-8", "Host header must be localhost or 127.0.0.1");
            return;
        }

        if (iequals(upgradeHdr, "websocket")) {
            if (!iequals(method, "GET") || wsKeyHdr.empty()) {
                sendHttp(conn, 400, "Bad Request", "text/plain; charset=UTF-8", "Missing Sec-WebSocket-Key");
                return;
            }
            if (!isOriginAllowed(originHdr)) {
                self->logWarn("[mcp] rejected WebSocket upgrade from Origin: {}", originHdr);
                sendHttp(conn,
                         403,
                         "Forbidden",
                         "text/plain; charset=UTF-8",
                         "Rejected WebSocket connection from untrusted Origin. Set allowOrigins in "
                         "remote-debugging.json.");
                return;
            }

            AgentHostRef targetHost;
            if (rawPath == "/devtools/browser" || rawPath.starts_with("/devtools/browser/")) {
                targetHost = self->createBrowserAgentHost();
            } else if (rawPath.starts_with("/devtools/")) {
                const std::string_view rest  = rawPath.substr(std::string_view("/devtools/").size());
                const auto             slash = rest.find('/');
                if (slash != std::string_view::npos && slash > 0 && slash + 1 < rest.size()) {
                    self->materializeAllAgentHosts();
                    targetHost = self->getAgentHostForId(rest.substr(slash + 1));
                }
            }

            if (!targetHost) {
                sendHttp(conn, 404, "Not Found", "text/plain; charset=UTF-8", "No such DevTools target");
                return;
            }

            conn->cdpClient =
                    self->attachExternalCdpClient(targetHost.get(), &onWsCdpMessage, &onWsTargetClosed, conn);
            targetHost.reset();
            if (!conn->cdpClient) {
                sendHttp(conn,
                         500,
                         "Internal Server Error",
                         "text/plain; charset=UTF-8",
                         "Failed to attach CDP session");
                return;
            }

            conn->upgraded           = true;
            const std::string accept = computeWsAccept(wsKeyHdr);
            std::string       hs     = std::format("HTTP/1.1 101 Switching Protocols\r\n"
                                                   "Upgrade: websocket\r\n"
                                                   "Connection: Upgrade\r\n"
                                                   "Sec-WebSocket-Accept: {}\r\n\r\n",
                                                   accept);
            sendRaw(conn, std::move(hs), false);
            self->logInfo("[mcp] WebSocket connected: path={}", rawPath);
            return;
        }

        const std::string effectiveHost = [&]() -> std::string {
            if (hostHdr.empty())
                return std::format("127.0.0.1:{}", boundPort);
            if (hostHdr.starts_with('[')) {
                const auto rb = hostHdr.find(']');
                if (rb != std::string::npos && rb + 1 < hostHdr.size() && hostHdr[rb + 1] == ':')
                    return hostHdr;
                return std::format("{}:{}", hostHdr, boundPort);
            }
            if (hostHdr.find(':') != std::string::npos)
                return hostHdr;
            return std::format("{}:{}", hostHdr, boundPort);
        }();

        if (rawPath == "/json/version" || rawPath == "/json/version/") {
            nlohmann::json j = {
                    {"Browser", browserProduct},
                    {"Protocol-Version", protocolVersion},
                    {"User-Agent", userAgent},
                    {"V8-Version", v8Version},
                    {"WebKit-Version", webkitVersion},
                    {"webSocketDebuggerUrl", std::format("ws://{}/devtools/browser/{}", effectiveHost, browserGuid)},
            };
            sendHttp(conn, 200, "OK", "application/json; charset=UTF-8", j.dump(2));
            return;
        }

        if (rawPath == "/json" || rawPath == "/json/" || rawPath == "/json/list" || rawPath == "/json/list/") {
            const bool     includeTabs = (rawQuery == "for_tab");
            nlohmann::json list        = nlohmann::json::array();
            for (const auto& hostRef: self->enumerateAllAgentHosts()) {
                void* const       host = hostRef.get();
                const std::string type = self->agentHostString(host, kAhGetTypeVtOff);
                const std::string url  = self->agentHostGurl(host, kAhGetUrlVtOff);
                if (type != "browser" && (includeTabs || type != "tab") && !url.starts_with("devtools://")) {
                    const std::string id       = self->agentHostString(host, kAhGetIdVtOff);
                    const std::string parentId = self->agentHostString(host, kAhGetParentIdVtOff);
                    const std::string title    = self->agentHostString(host, kAhGetTitleVtOff);
                    const std::string desc     = self->agentHostString(host, kAhGetDescriptionVtOff);
                    const std::string favicon  = self->agentHostGurl(host, kAhGetFaviconUrlVtOff);
                    const std::string wsKind = (type == "worker" || type == "service_worker" || type == "shared_worker")
                                                       ? "worker"
                                                       : (type == "tab" ? "tab" : "page");
                    const std::string wsPath = std::format("{}/devtools/{}/{}", effectiveHost, wsKind, id);

                    nlohmann::json item = {
                            {"description", desc},
                            {"devtoolsFrontendUrl", "/devtools/inspector.html?ws=" + wsPath},
                            {"id", id},
                            {"title", title},
                            {"type", type},
                            {"url", url},
                            {"webSocketDebuggerUrl", "ws://" + wsPath},
                    };
                    if (!favicon.empty())
                        item["faviconUrl"] = favicon;
                    if (!parentId.empty())
                        item["parentId"] = parentId;
                    list.push_back(std::move(item));
                }
            }
            sendHttp(conn, 200, "OK", "application/json; charset=UTF-8", list.dump(2));
            return;
        }

        if (rawPath == "/json/protocol" || rawPath == "/json/protocol/") {
            if (cachedProtocolJson.empty()) {
                if (const std::string* js = self->decodeResource("core/protocol_client/protocol_client.js")) {
                    cachedProtocolJson = buildProtocolJsonFromFrontendJs(*js, protocolVersion);
                } else {
                    cachedProtocolJson = R"({"version":{"major":"1","minor":"3"},"domains":[]})";
                }
            }
            sendHttp(conn, 200, "OK", "application/json; charset=UTF-8", cachedProtocolJson);
            return;
        }

        if (rawPath == "/json/new" || rawPath.starts_with("/json/new/")) {
            if (!iequals(method, "PUT")) {
                sendHttp(conn,
                         405,
                         "Method Not Allowed",
                         "text/plain; charset=UTF-8",
                         "Using unsafe HTTP verb GET to invoke /json/new. Action supports only PUT verb.",
                         "Allow: PUT\r\n");
                return;
            }
            sendHttp(conn, 500, "Internal Server Error", "text/plain; charset=UTF-8", "Could not create new page");
            return;
        }

        if (rawPath == "/" || rawPath == "/index.html") {
            std::string html = "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
                               "<title>Inspectable pages</title>"
                               "<style>body{font-family:system-ui,sans-serif;margin:24px}li{margin:10px 0}"
                               "a{color:#1a73e8;text-decoration:none}a:hover{text-decoration:underline}"
                               ".url{color:#5f6368;font-size:12px}</style></head><body>"
                               "<h2>Inspectable pages</h2><ul>";
            for (const auto& hostRef: self->enumerateAllAgentHosts()) {
                void* const       host = hostRef.get();
                const std::string type = self->agentHostString(host, kAhGetTypeVtOff);
                const std::string url  = self->agentHostGurl(host, kAhGetUrlVtOff);
                if (type != "browser" && type != "tab" && !url.starts_with("devtools://")) {
                    const std::string id    = self->agentHostString(host, kAhGetIdVtOff);
                    const std::string title = self->agentHostString(host, kAhGetTitleVtOff);
                    const std::string href =
                            std::format("/devtools/inspector.html?ws=127.0.0.1:{}/devtools/page/{}", boundPort, id);
                    html += std::format("<li><a href=\"{}\">{}</a><div class=\"url\">{}</div></li>",
                                        htmlEscape(href),
                                        htmlEscape(title.empty() ? "(untitled)" : title),
                                        htmlEscape(url));
                }
            }
            html += "</ul></body></html>";
            sendHttp(conn, 200, "OK", "text/html; charset=UTF-8", html);
            return;
        }

        if (rawPath.starts_with("/devtools/")) {
            std::string_view rel = rawPath.substr(std::string_view("/devtools/").size());
            if (rel.starts_with("bundled/"))
                rel.remove_prefix(std::string_view("bundled/").size());
            if (!rel.empty()) {
                if (const std::string* asset = self->decodeResource(std::string(rel))) {
                    sendHttp(conn, 200, "OK", mimeTypeForPath(rel), *asset);
                    return;
                }
            }
            sendHttp(conn, 404, "Not Found", "text/plain; charset=UTF-8", "DevTools resource not found");
            return;
        }

        if (rawPath.starts_with("/json/activate/")) {
            const auto id = rawPath.substr(std::string_view("/json/activate/").size());
            self->materializeAllAgentHosts();
            if (auto host = self->getAgentHostForId(id)) {
                if (self->agentHostBool(host.get(), kAhActivateVtOff)) {
                    sendHttp(conn, 200, "OK", "text/plain; charset=UTF-8", "Target activated");
                    return;
                }
            }
            sendHttp(conn, 404, "Not Found", "text/plain; charset=UTF-8", "Could not activate target");
            return;
        }

        if (rawPath.starts_with("/json/close/")) {
            const auto id = rawPath.substr(std::string_view("/json/close/").size());
            self->materializeAllAgentHosts();
            if (auto host = self->getAgentHostForId(id)) {
                if (self->agentHostBool(host.get(), kAhCloseVtOff)) {
                    sendHttp(conn, 200, "OK", "text/plain; charset=UTF-8", "Target is closing");
                    return;
                }
            }
            sendHttp(conn, 404, "Not Found", "text/plain; charset=UTF-8", "No such target id");
            return;
        }

        sendHttp(conn, 404, "Not Found", "text/plain; charset=UTF-8", "Unknown DevTools HTTP endpoint");
    }

    void processWsFrames(Conn* conn) {
        while (!conn->closing && conn->rxBuf.size() >= 2u) {
            const auto*   p      = reinterpret_cast<const std::uint8_t*>(conn->rxBuf.data());
            const bool    fin    = (p[0] & 0x80u) != 0;
            const auto    opcode = static_cast<std::uint8_t>(p[0] & 0x0Fu);
            const bool    masked = (p[1] & 0x80u) != 0;
            std::uint64_t payLen = p[1] & 0x7Fu;
            std::size_t   hdrLen = 2u;

            if (!masked) {
                closeConn(conn); // RFC 6455: client-to-server frames MUST be masked
                return;
            }
            if (payLen == 126u) {
                if (conn->rxBuf.size() < 4u)
                    return;
                payLen = (static_cast<std::uint64_t>(p[2]) << 8) | static_cast<std::uint64_t>(p[3]);
                hdrLen = 4u;
            } else if (payLen == 127u) {
                if (conn->rxBuf.size() < 10u)
                    return;
                payLen = 0;
                for (int i = 0; i < 8; ++i)
                    payLen = (payLen << 8) | static_cast<std::uint64_t>(p[2 + i]);
                hdrLen = 10u;
            }

            if (payLen > kMaxWsFrameBytes) {
                closeConn(conn);
                return;
            }
            const std::size_t totalFrame = hdrLen + 4u + static_cast<std::size_t>(payLen);
            if (conn->rxBuf.size() < totalFrame)
                return;

            std::uint8_t maskKey[4];
            std::memcpy(maskKey, p + hdrLen, 4u);
            std::string frameData(conn->rxBuf.data() + hdrLen + 4u, static_cast<std::size_t>(payLen));
            for (std::size_t i = 0; i < frameData.size(); ++i)
                frameData[i] = static_cast<char>(static_cast<std::uint8_t>(frameData[i]) ^ maskKey[i & 3u]);

            conn->rxBuf.erase(0u, totalFrame);

            if (opcode == 0x08u) { // Close
                sendRaw(conn,
                        encodeWsFrame(0x08u,
                                      std::string_view(frameData.data(), std::min<std::size_t>(frameData.size(), 2u))),
                        true);
                return;
            }
            if (opcode == 0x09u) { // Ping -> Pong
                sendRaw(conn, encodeWsFrame(0x0Au, frameData), false);
                continue;
            }
            if (opcode == 0x0Au) { // Pong
                continue;
            }

            if (opcode == 0x01u || opcode == 0x02u) {
                if (fin) {
                    if (conn->cdpClient && !frameData.empty())
                        conn->cdpClient.send(frameData);
                } else {
                    conn->fragOpcode = opcode;
                    conn->fragBuf    = std::move(frameData);
                }
            } else if (opcode == 0x00u) { // Continuation
                if (conn->fragBuf.size() + frameData.size() > kMaxWsFrameBytes) {
                    closeConn(conn);
                    return;
                }
                conn->fragBuf.append(frameData);
                if (fin) {
                    std::string complete = std::move(conn->fragBuf);
                    conn->fragBuf.clear();
                    conn->fragOpcode = 0;
                    if (conn->cdpClient && !complete.empty())
                        conn->cdpClient.send(complete);
                }
            } else {
                closeConn(conn);
                return;
            }
        }
    }

    static void onUvAlloc(void* /*handle*/, std::size_t suggested, UvBuf* buf) {
        const std::size_t sz = std::clamp<std::size_t>(suggested, 4096u, 65536u);
        buf->base            = std::make_unique_for_overwrite<char[]>(sz).release();
#if defined(CloverNT_SYSTEM_WINDOWS)
        buf->len = static_cast<unsigned long>(sz);
#else
        buf->len = sz;
#endif
    }

    static void onUvRead(void* stream, std::ptrdiff_t nread, const UvBuf* buf) {
        std::unique_ptr<char[]> readBuf(buf ? buf->base : nullptr);
        auto*                   conn = static_cast<Conn*>(getHandleData(stream));
        if (nread > 0 && readBuf && conn && !conn->closing) {
            conn->rxBuf.append(readBuf.get(), static_cast<std::size_t>(nread));
            readBuf.reset();

            if (!conn->upgraded) {
                const auto hdrEnd = conn->rxBuf.find("\r\n\r\n");
                if (hdrEnd == std::string::npos) {
                    if (conn->rxBuf.size() > kMaxHttpHdrBytes)
                        conn->srv->sendHttp(
                                conn, 431, "Request Header Fields Too Large", "text/plain", "Headers too large");
                    return;
                }
                const std::string hdrBlock = conn->rxBuf.substr(0u, hdrEnd);
                conn->rxBuf.erase(0u, hdrEnd + 4u);
                conn->srv->handleHttpRequest(conn, hdrBlock);
                if (!conn->closing && conn->upgraded && !conn->rxBuf.empty())
                    conn->srv->processWsFrames(conn);
            } else {
                conn->srv->processWsFrames(conn);
            }
            return;
        }

        if (nread < 0 && conn && !conn->closing)
            conn->srv->closeConn(conn);
    }

    static void onUvConnection(void* server, int status) {
        auto* srv = static_cast<RemoteServerState*>(getHandleData(server));
        if (!srv || status < 0)
            return;
        auto conn = std::make_unique<Conn>();
        conn->tcpStorage.assign(srv->tcpHandleBytes, 0u);
        conn->srv = srv;
        setHandleData(conn->handle(), conn.get());

        srv->conns.reserve(srv->conns.size() + 1u);
        if (srv->uv.tcpInit(srv->loop, conn->handle()) != 0)
            return;
        Conn* raw = conn.release();
        srv->conns.push_back(raw);
        if (srv->uv.accept(server, raw->handle()) == 0) {
            if (srv->uv.tcpNodelay)
                srv->uv.tcpNodelay(raw->handle(), 1);
            if (srv->uv.readStart(raw->handle(), &onUvAlloc, &onUvRead) == 0)
                return;
        }
        srv->closeConn(raw);
    }

    void shutdown() {
        for (auto* conn: std::vector<Conn*>(conns)) {
            conn->srv = nullptr;
            closeConn(conn, true);
        }
        conns.clear();
        listening = false;
        serverHandle.reset();
    }

    // Disarm all foreign libuv/CDP handles without dereferencing QQNT.dll state during CRT exit.
    void abandon() noexcept {
        for (auto* conn: conns) {
            if (conn) {
                conn->srv = nullptr;
                conn->cdpClient.release();
            }
        }
        conns.clear();
        listening = false;
        serverHandle.abandon();
    }
};

NativeDevTools::NativeDevTools() = default;

NativeDevTools::~NativeDevTools() {
    // Never dereference foreign Chromium/Mojo/libuv pointers during CRT process-exit teardown.
    if (mRemoteServer)
        mRemoteServer->abandon();
    for (auto& c: mCdpClients) {
        if (c) {
            c->agentHost.release();
            c->drainTimer.abandon();
        }
    }
    for (auto& ch: mHostChannels) {
        if (ch) {
            ch->frontendEc.release();
            ch->hostEc.release();
        }
    }
}

void NativeDevTools::startRemoteDebuggingServer() {
    if (!mCdp || !mCreateForBrowser) {
        logWarn("[mcp] core CDP / CreateForBrowser unavailable — remote debugging server disabled");
        return;
    }

    const auto mod = Memory::FindModule(kModule);
    if (!mod)
        return;

    mRemoteServer       = std::make_unique<RemoteServerState>();
    mRemoteServer->self = this;

    auto ex = [&](const char* symName) -> void* {
        if (const auto a = mod->findExport(symName))
            return reinterpret_cast<void*>(*a);
        return nullptr;
    };
    auto& uv          = mRemoteServer->uv;
    uv.defaultLoop    = mUvDefaultLoop ? mUvDefaultLoop : reinterpret_cast<UvDefaultLoopFn*>(ex("uv_default_loop"));
    uv.handleSize     = mUvHandleSize ? mUvHandleSize : reinterpret_cast<UvSizeFn*>(ex("uv_handle_size"));
    uv.reqSize        = reinterpret_cast<UvSizeFn*>(ex("uv_req_size"));
    uv.tcpInit        = reinterpret_cast<UvTcpInitFn*>(ex("uv_tcp_init"));
    uv.tcpNodelay     = reinterpret_cast<UvTcpNodelayFn*>(ex("uv_tcp_nodelay"));
    uv.ip4Addr        = reinterpret_cast<UvIp4AddrFn*>(ex("uv_ip4_addr"));
    uv.tcpBind        = reinterpret_cast<UvTcpBindFn*>(ex("uv_tcp_bind"));
    uv.tcpGetsockname = reinterpret_cast<UvGetsocknameFn*>(ex("uv_tcp_getsockname"));
    uv.listen         = reinterpret_cast<UvListenFn*>(ex("uv_listen"));
    uv.accept         = reinterpret_cast<UvAcceptFn*>(ex("uv_accept"));
    uv.readStart      = reinterpret_cast<UvReadStartFn*>(ex("uv_read_start"));
    uv.readStop       = reinterpret_cast<UvReadStopFn*>(ex("uv_read_stop"));
    uv.write          = reinterpret_cast<UvWriteFn*>(ex("uv_write"));
    uv.close          = mUvClose ? mUvClose : reinterpret_cast<UvCloseFn*>(ex("uv_close"));
    uv.isClosing      = mUvIsClosing ? mUvIsClosing : reinterpret_cast<UvIsClosingFn*>(ex("uv_is_closing"));

    if (!uv.complete()) {
        logWarn("[mcp] exported libuv symbols incomplete — remote debugging server disabled");
        mRemoteServer.reset();
        return;
    }
    if (uv.handleSize)
        mRemoteServer->tcpHandleBytes = std::max<std::size_t>(512u, uv.handleSize(kUvTcpHandleType));
    if (uv.reqSize)
        mRemoteServer->writeReqBytes = std::max<std::size_t>(256u, uv.reqSize(kUvWriteReqType));

    // Load or initialize remote-debugging.json in configDir()
    std::error_code             ec;
    const std::filesystem::path cfgDir  = configDir();
    const std::filesystem::path cfgPath = cfgDir / "remote-debugging.json";
    std::filesystem::create_directories(cfgDir, ec);
    if (std::filesystem::exists(cfgPath, ec)) {
        std::ifstream f(cfgPath);
        auto          j = nlohmann::json::parse(f, nullptr, false);
        if (j.is_object()) {
            if (j.contains("enabled") && j["enabled"].is_boolean())
                mRemoteServer->enabled = j["enabled"].get<bool>();
            if (j.contains("port") && j["port"].is_number_integer())
                mRemoteServer->configuredPort = j["port"].get<int>();
            if (j.contains("fallbackToDynamicPort") && j["fallbackToDynamicPort"].is_boolean())
                mRemoteServer->fallbackDynamicPort = j["fallbackToDynamicPort"].get<bool>();
            if (j.contains("allowOrigins") && j["allowOrigins"].is_array()) {
                for (const auto& item: j["allowOrigins"])
                    if (item.is_string())
                        mRemoteServer->allowOrigins.push_back(item.get<std::string>());
            }
        }
    } else {
        nlohmann::json defaults = {
                {"enabled", true},
                {"port", 9222},
                {"fallbackToDynamicPort", true},
                {"allowOrigins", nlohmann::json::array()},
        };
        std::ofstream out(cfgPath, std::ios::trunc);
        if (out)
            out << defaults.dump(2) << '\n';
    }

    {
        std::string envVal;
#if defined(_WIN32)
        char*       buf = nullptr;
        std::size_t len = 0;
        if (_dupenv_s(&buf, &len, "CLOVERNT_CDP_PORT") == 0 && buf) {
            std::unique_ptr<char, decltype(&std::free)> envGuard(buf, &std::free);
            envVal.assign(envGuard.get());
        }
#else
        if (const char* envPort = std::getenv("CLOVERNT_CDP_PORT"))
            envVal.assign(envPort);
#endif
        if (!envVal.empty()) {
            const int p = std::atoi(envVal.c_str());
            if (envVal == "0") {
                mRemoteServer->enabled = false;
            } else if (p > 0 && p <= 65535) {
                mRemoteServer->configuredPort = p;
            }
        }
    }

    if (!mRemoteServer->enabled) {
        logInfo("[mcp] remote debugging disabled via configuration");
        mRemoteServer.reset();
        return;
    }

    mRemoteServerWanted = true;
    if (mNodeEnv.load(std::memory_order_relaxed)) {
        tryStartRemoteDebuggingOnLoop(mIsolateGetCurrent ? mIsolateGetCurrent() : nullptr);
    } else {
        logInfo("[mcp] waiting for Browser Node uv_loop to bind 127.0.0.1:{}", mRemoteServer->configuredPort);
    }
}

void NativeDevTools::tryStartRemoteDebuggingOnLoop(void* isolate) {
    if (!mRemoteServerWanted || !mRemoteServer || mRemoteServer->listening)
        return;

    void* loop = nullptr;
    if (isolate && mGetEventLoop)
        loop = mGetEventLoop(isolate);
    if (!loop && mRemoteServer->uv.defaultLoop)
        loop = mRemoteServer->uv.defaultLoop();
    if (!loop) {
        logWarn("[mcp] could not obtain uv_loop_t — remote debugging server not started");
        return;
    }
    mRemoteServerWanted = false;
    mRemoteServer->loop = loop;
    if (!mBrowserUvLoop)
        mBrowserUvLoop = loop;

    // Probe native BrowserDevToolsAgentHost + Browser.getVersion for 100% authentic runtime metadata
    if (auto probe = createBrowserAgentHost()) {
        mRemoteServer->browserGuid = agentHostString(probe.get(), kAhGetIdVtOff);
        const std::string title    = agentHostString(probe.get(), kAhGetTitleVtOff);
        if (!title.empty())
            mRemoteServer->browserProduct = title;

        std::string verReply;
        auto        onProbeMsg = [](void* user, const char* data, std::size_t size) {
            static_cast<std::string*>(user)->assign(data, size);
        };
        if (auto probeClient = attachExternalCdpClient(probe.get(), +onProbeMsg, nullptr, &verReply)) {
            constexpr std::string_view kReq = R"({"id":1,"method":"Browser.getVersion"})";
            probeClient.send(kReq);
        }
        if (!verReply.empty()) {
            const auto vj = nlohmann::json::parse(verReply, nullptr, false);
            if (vj.is_object() && vj.contains("result") && vj["result"].is_object()) {
                const auto& r = vj["result"];
                if (r.contains("product") && r["product"].is_string())
                    mRemoteServer->browserProduct = r["product"].get<std::string>();
                if (r.contains("protocolVersion") && r["protocolVersion"].is_string())
                    mRemoteServer->protocolVersion = r["protocolVersion"].get<std::string>();
                if (r.contains("userAgent") && r["userAgent"].is_string())
                    mRemoteServer->userAgent = r["userAgent"].get<std::string>();
                if (r.contains("jsVersion") && r["jsVersion"].is_string())
                    mRemoteServer->v8Version = r["jsVersion"].get<std::string>();
                if (r.contains("revision") && r["revision"].is_string()) {
                    const std::string rev        = r["revision"].get<std::string>();
                    mRemoteServer->webkitVersion = rev.empty() ? "537.36" : ("537.36 (" + rev + ")");
                }
            }
        }
    }
    if (mRemoteServer->browserGuid.empty())
        mRemoteServer->browserGuid = randomUuid();

    auto tryBindAndListen = [&](int port) -> bool {
        RemoteServerState::UvTcpServerHandle h;
        if (!h.init(mRemoteServer->uv, loop, mRemoteServer->tcpHandleBytes, mRemoteServer.get()))
            return false;

        alignas(8) std::uint8_t addr[32] = {};
        if (mRemoteServer->uv.ip4Addr("127.0.0.1", port, addr) != 0 ||
            mRemoteServer->uv.tcpBind(h.get(), addr, 0u) != 0 ||
            mRemoteServer->uv.listen(h.get(), 128, &RemoteServerState::onUvConnection) != 0) {
            return false;
        }

        mRemoteServer->serverHandle          = std::move(h);
        alignas(8) std::uint8_t sockName[32] = {};
        int                     nameLen      = sizeof(sockName);
        if (mRemoteServer->uv.tcpGetsockname(mRemoteServer->serverHandle.get(), sockName, &nameLen) == 0)
            mRemoteServer->boundPort = (static_cast<int>(sockName[2]) << 8) | static_cast<int>(sockName[3]);
        else
            mRemoteServer->boundPort = port;
        return true;
    };

    const int wantPort = std::clamp(mRemoteServer->configuredPort, 0, 65535);
    bool      ok       = tryBindAndListen(wantPort);
    if (!ok && wantPort != 0 && mRemoteServer->fallbackDynamicPort) {
        logWarn("[mcp] 127.0.0.1:{} busy — falling back to dynamic port", wantPort);
        ok = tryBindAndListen(0);
    }
    if (!ok) {
        logError("[mcp] failed to bind remote debugging server on 127.0.0.1:{}", wantPort);
        return;
    }

    mRemoteServer->listening = true;
    const std::string wsRel  = "/devtools/browser/" + mRemoteServer->browserGuid;
    {
        std::error_code ec;
        std::filesystem::create_directories(configDir(), ec);
        std::ofstream activePort(configDir() / "DevToolsActivePort", std::ios::trunc);
        if (activePort)
            activePort << mRemoteServer->boundPort << '\n' << wsRel << '\n';
    }

    logInfo("[mcp] DevTools listening on ws://127.0.0.1:{}{} (HTTP: http://127.0.0.1:{}/json/version)",
            mRemoteServer->boundPort,
            wsRel,
            mRemoteServer->boundPort);
}

} // namespace ndt
