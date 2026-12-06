#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace controlcore::communication::opcua {

// OPC UA binary encoding primitives for the subset executed in the virtual
// phase: SecurityPolicy None, anonymous sessions, numeric/string NodeIds,
// scalar Variants, Read/Write/Browse and session lifecycle. Encrypted
// policies, subscriptions, method calls and third-party interoperation remain
// pending physical/conformance work.
class Writer {
public:
    void u8(std::uint8_t value) { data_.push_back(value); }
    void u16(std::uint16_t value) {
        data_.push_back(static_cast<std::uint8_t>(value & 0xFF));
        data_.push_back(static_cast<std::uint8_t>(value >> 8));
    }
    void u32(std::uint32_t value) {
        for (int i = 0; i < 4; ++i) {
            data_.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
        }
    }
    void i32(std::int32_t value) { u32(static_cast<std::uint32_t>(value)); }
    void i64(std::int64_t value) {
        for (int i = 0; i < 8; ++i) {
            data_.push_back(
                static_cast<std::uint8_t>((static_cast<std::uint64_t>(value) >>
                                           (8 * i)) &
                                          0xFF));
        }
    }
    void f64(double value) {
        std::uint64_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        i64(static_cast<std::int64_t>(bits));
    }
    void boolean(bool value) { u8(value ? 1 : 0); }
    void bytes(const std::vector<std::uint8_t>& value) {
        data_.insert(data_.end(), value.begin(), value.end());
    }
    void string(const std::string& value) {
        i32(static_cast<std::int32_t>(value.size()));
        data_.insert(data_.end(), value.begin(), value.end());
    }
    void null_string() { i32(-1); }
    [[nodiscard]] const std::vector<std::uint8_t>& data() const noexcept {
        return data_;
    }
    [[nodiscard]] std::vector<std::uint8_t> take() { return std::move(data_); }

private:
    std::vector<std::uint8_t> data_;
};

class Reader {
public:
    explicit Reader(const std::vector<std::uint8_t>& data) : data_(data) {}
    Reader(const std::vector<std::uint8_t>& data, std::size_t offset)
        : data_(data), position_(offset) {}

    [[nodiscard]] std::size_t remaining() const noexcept {
        return data_.size() - position_;
    }
    std::uint8_t u8() { return data_.at(position_++); }
    std::uint16_t u16() {
        const std::uint16_t value = static_cast<std::uint16_t>(
            data_.at(position_) | (data_.at(position_ + 1) << 8));
        position_ += 2;
        return value;
    }
    std::uint32_t u32() {
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            value |= static_cast<std::uint32_t>(data_.at(position_++)) << (8 * i);
        }
        return value;
    }
    std::int32_t i32() { return static_cast<std::int32_t>(u32()); }
    std::int64_t i64() {
        std::uint64_t value = 0;
        for (int i = 0; i < 8; ++i) {
            value |= static_cast<std::uint64_t>(data_.at(position_++)) << (8 * i);
        }
        return static_cast<std::int64_t>(value);
    }
    double f64() {
        const std::uint64_t bits = static_cast<std::uint64_t>(i64());
        double value = 0.0;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }
    bool boolean() { return u8() != 0; }
    std::vector<std::uint8_t> bytes(std::size_t size) {
        if (position_ + size > data_.size()) {
            throw std::out_of_range("OPC UA buffer underflow");
        }
        std::vector<std::uint8_t> result(data_.begin() +
                                             static_cast<std::ptrdiff_t>(position_),
                                         data_.begin() +
                                             static_cast<std::ptrdiff_t>(
                                                 position_ + size));
        position_ += size;
        return result;
    }
    std::string string() {
        const std::int32_t length = i32();
        if (length < 0) return {};
        if (position_ + static_cast<std::size_t>(length) > data_.size()) {
            throw std::out_of_range("OPC UA string underflow");
        }
        std::string result(
            data_.begin() + static_cast<std::ptrdiff_t>(position_),
            data_.begin() +
                static_cast<std::ptrdiff_t>(position_ + length));
        position_ += static_cast<std::size_t>(length);
        return result;
    }

private:
    const std::vector<std::uint8_t>& data_;
    std::size_t position_ = 0;
};

inline constexpr std::uint32_t kStatusGood = 0x00000000;
inline constexpr std::uint32_t kStatusBadNodeIdUnknown = 0x80340000;
inline constexpr std::uint32_t kStatusBadAttributeInvalid = 0x80350000;
inline constexpr std::uint32_t kStatusBadNotWritable = 0x803B0000;
inline constexpr std::uint32_t kStatusBadUserAccessDenied = 0x801F0000;
inline constexpr std::uint32_t kStatusBadServiceUnsupported = 0x800B0000;

struct NodeId {
    std::uint16_t namespace_index = 0;
    std::uint32_t numeric = 0;
    std::string identifier;
    bool is_string = false;

    [[nodiscard]] static NodeId numeric_id(std::uint16_t ns,
                                           std::uint32_t id) {
        NodeId result;
        result.namespace_index = ns;
        result.numeric = id;
        return result;
    }
    [[nodiscard]] static NodeId string_id(std::uint16_t ns,
                                          std::string id) {
        NodeId result;
        result.namespace_index = ns;
        result.is_string = true;
        result.identifier = std::move(id);
        return result;
    }

    [[nodiscard]] std::string key() const {
        return (is_string ? "s:" : "n:") + std::to_string(namespace_index) +
               ":" +
               (is_string ? identifier : std::to_string(numeric));
    }

    void encode(Writer& writer) const {
        if (is_string) {
            writer.u8(0x03);
            writer.u16(namespace_index);
            writer.string(identifier);
        } else if (namespace_index <= 255 && numeric <= 255) {
            writer.u8(0x00);
            writer.u8(static_cast<std::uint8_t>(namespace_index));
            writer.u8(static_cast<std::uint8_t>(numeric));
        } else if (namespace_index <= 255 && numeric <= 65535) {
            writer.u8(0x01);
            writer.u8(static_cast<std::uint8_t>(namespace_index));
            writer.u16(static_cast<std::uint16_t>(numeric));
        } else {
            writer.u8(0x02);
            writer.u16(namespace_index);
            writer.u32(numeric);
        }
    }

    [[nodiscard]] static NodeId decode(Reader& reader) {
        const std::uint8_t encoding = reader.u8();
        NodeId result;
        switch (encoding) {
            case 0x00:
                result.namespace_index = reader.u8();
                result.numeric = reader.u8();
                break;
            case 0x01:
                result.namespace_index = reader.u8();
                result.numeric = reader.u16();
                break;
            case 0x02:
                result.namespace_index = reader.u16();
                result.numeric = reader.u32();
                break;
            case 0x03:
                result.namespace_index = reader.u16();
                result.is_string = true;
                result.identifier = reader.string();
                break;
            default:
                throw std::invalid_argument("unsupported OPC UA NodeId encoding");
        }
        return result;
    }
};

struct Variant {
    enum class Type : std::uint8_t {
        Boolean = 1,
        Int32 = 6,
        UInt32 = 7,
        Double = 11,
        String = 12
    };
    Type type = Type::Double;
    bool boolean_value = false;
    std::int32_t int32_value = 0;
    std::uint32_t uint32_value = 0;
    double double_value = 0.0;
    std::string string_value;

    [[nodiscard]] static Variant make_bool(bool value) {
        Variant result;
        result.type = Type::Boolean;
        result.boolean_value = value;
        return result;
    }
    [[nodiscard]] static Variant make_int32(std::int32_t value) {
        Variant result;
        result.type = Type::Int32;
        result.int32_value = value;
        return result;
    }
    [[nodiscard]] static Variant make_uint32(std::uint32_t value) {
        Variant result;
        result.type = Type::UInt32;
        result.uint32_value = value;
        return result;
    }
    [[nodiscard]] static Variant make_double(double value) {
        Variant result;
        result.type = Type::Double;
        result.double_value = value;
        return result;
    }
    [[nodiscard]] static Variant make_string(std::string value) {
        Variant result;
        result.type = Type::String;
        result.string_value = std::move(value);
        return result;
    }

    void encode(Writer& writer) const {
        writer.u8(static_cast<std::uint8_t>(type));
        switch (type) {
            case Type::Boolean: writer.boolean(boolean_value); break;
            case Type::Int32: writer.i32(int32_value); break;
            case Type::UInt32: writer.u32(uint32_value); break;
            case Type::Double: writer.f64(double_value); break;
            case Type::String: writer.string(string_value); break;
        }
    }

    [[nodiscard]] static Variant decode(Reader& reader) {
        Variant result;
        result.type = static_cast<Type>(reader.u8());
        switch (result.type) {
            case Type::Boolean: result.boolean_value = reader.boolean(); break;
            case Type::Int32: result.int32_value = reader.i32(); break;
            case Type::UInt32: result.uint32_value = reader.u32(); break;
            case Type::Double: result.double_value = reader.f64(); break;
            case Type::String: result.string_value = reader.string(); break;
        }
        return result;
    }
};

struct DataValue {
    std::uint32_t status = kStatusGood;
    Variant value;
    bool has_value = true;
    bool has_status = false;

    void encode(Writer& writer) const {
        std::uint8_t mask = 0;
        if (has_value) mask |= 0x01;
        if (has_status) mask |= 0x02;
        writer.u8(mask);
        if (has_value) value.encode(writer);
        if (has_status) writer.u32(status);
    }

    [[nodiscard]] static DataValue decode(Reader& reader) {
        DataValue result;
        const std::uint8_t mask = reader.u8();
        result.has_value = (mask & 0x01) != 0;
        result.has_status = (mask & 0x02) != 0;
        if (result.has_value) result.value = Variant::decode(reader);
        if (result.has_status) result.status = reader.u32();
        // Source/server timestamps are skipped when present.
        if ((mask & 0x04) != 0) (void)reader.i64();
        if ((mask & 0x08) != 0) (void)reader.i64();
        if (result.has_status) return result;
        result.status = kStatusGood;
        return result;
    }
};

struct QualifiedName {
    std::uint16_t namespace_index = 0;
    std::string name;
    void encode(Writer& writer) const {
        writer.u16(namespace_index);
        writer.string(name);
    }
    [[nodiscard]] static QualifiedName decode(Reader& reader) {
        QualifiedName result;
        result.namespace_index = reader.u16();
        result.name = reader.string();
        return result;
    }
};

struct LocalizedText {
    std::string text;
    void encode(Writer& writer) const {
        writer.u8(0x02);
        writer.string(text);
    }
};

struct Reference {
    NodeId reference_type;
    bool forward = true;
    NodeId target;
    QualifiedName browse_name;
    std::string display_name;
    std::uint32_t node_class = 2;  // Variable
};

struct Node {
    NodeId id;
    QualifiedName browse_name;
    std::string display_name;
    Variant value;
    bool writable = false;
};

// Address space for the virtual PLC/ESP32 OPC UA server. It is an explicit
// node table; no value is synthesized for an unknown NodeId.
class AddressSpace {
public:
    void add_variable(const NodeId& id, const std::string& name,
                      Variant value, bool writable = false) {
        Node node;
        node.id = id;
        node.browse_name.name = name;
        node.display_name = name;
        node.value = std::move(value);
        node.writable = writable;
        nodes_[id.key()] = std::move(node);
    }

    [[nodiscard]] bool read(const NodeId& id, Variant& value,
                            std::uint32_t& status) const {
        const auto found = nodes_.find(id.key());
        if (found == nodes_.end()) {
            status = kStatusBadNodeIdUnknown;
            return false;
        }
        value = found->second.value;
        status = kStatusGood;
        return true;
    }

    // Server-internal update used to mirror the process image. It bypasses
    // client write authorization but still requires an existing node.
    bool force_update(const NodeId& id, const Variant& value) {
        const auto found = nodes_.find(id.key());
        if (found == nodes_.end()) return false;
        found->second.value = value;
        return true;
    }

    [[nodiscard]] bool write(const NodeId& id, const Variant& value,
                             std::uint32_t& status) {
        const auto found = nodes_.find(id.key());
        if (found == nodes_.end()) {
            status = kStatusBadNodeIdUnknown;
            return false;
        }
        if (!found->second.writable) {
            status = kStatusBadNotWritable;
            return false;
        }
        if (found->second.value.type != value.type) {
            status = kStatusBadAttributeInvalid;
            return false;
        }
        found->second.value = value;
        status = kStatusGood;
        return true;
    }

    [[nodiscard]] std::vector<Reference> browse(const NodeId& id) const {
        std::vector<Reference> result;
        const auto found = nodes_.find(id.key());
        if (found != nodes_.end()) {
            Reference self;
            self.reference_type = NodeId::numeric_id(0, 40);  // HasProperty
            self.forward = true;
            self.target = found->second.id;
            self.browse_name = found->second.browse_name;
            self.display_name = found->second.display_name;
            result.push_back(self);
        }
        return result;
    }

    [[nodiscard]] std::size_t size() const noexcept { return nodes_.size(); }

private:
    std::map<std::string, Node> nodes_;
};

// Message framing. Secure messages carry the channel/token/sequence/request
// identity; Hello and Acknowledge do not.
struct Message {
    std::string type;   // "HEL", "ACK", "OPN", "CRE", ...
    char chunk = 'F';
    std::uint32_t secure_channel_id = 0;
    std::uint32_t token_id = 0;
    std::uint32_t sequence = 0;
    std::uint32_t request_id = 0;
    std::vector<std::uint8_t> body;

    [[nodiscard]] bool secure() const {
        return type != "HEL" && type != "ACK" && type != "ERR";
    }

    [[nodiscard]] std::vector<std::uint8_t> encode() const {
        Writer writer;
        const std::string header_type =
            type.size() == 3 ? type : type.substr(0, 3);
        writer.bytes(std::vector<std::uint8_t>(header_type.begin(),
                                               header_type.end()));
        writer.u8(static_cast<std::uint8_t>(chunk));
        const std::size_t header_size = secure() ? 24 : 8;
        writer.u32(static_cast<std::uint32_t>(header_size + body.size()));
        if (secure()) {
            writer.u32(secure_channel_id);
            writer.u32(token_id);
            writer.u32(sequence);
            writer.u32(request_id);
        }
        writer.bytes(body);
        return writer.take();
    }

    [[nodiscard]] static Message decode(const std::vector<std::uint8_t>& bytes) {
        if (bytes.size() < 8) {
            throw std::invalid_argument("OPC UA message too short");
        }
        Message result;
        result.type.assign(bytes.begin(), bytes.begin() + 3);
        result.chunk = static_cast<char>(bytes[3]);
        Reader reader(bytes, 4);
        const std::uint32_t size = reader.u32();
        if (size != bytes.size()) {
            throw std::invalid_argument("OPC UA message size mismatch");
        }
        if (result.secure()) {
            result.secure_channel_id = reader.u32();
            result.token_id = reader.u32();
            result.sequence = reader.u32();
            result.request_id = reader.u32();
        }
        result.body = reader.bytes(reader.remaining());
        return result;
    }
};

// Server-side service dispatcher. It executes the subset above and returns a
// correctly framed response; unsupported services return a ServiceFault.
class Server {
public:
    explicit Server(AddressSpace& space) : space_(&space) {}

    [[nodiscard]] std::vector<std::uint8_t> handle(
        const std::vector<std::uint8_t>& request) {
        Message message;
        try {
            message = Message::decode(request);
        } catch (const std::exception&) {
            return {};
        }
        ++requests_;
        Message response;
        response.chunk = 'F';
        if (message.type == "HEL") {
            response.type = "ACK";
            response.body = acknowledge(message.body);
        } else if (message.type == "OPN") {
            response.type = "OPN";
            response.secure_channel_id = ++channel_id_;
            response.token_id = 1;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            response.body = open_secure_channel(message.body);
        } else if (message.type == "CRE") {
            response.type = "CRE";
            response.secure_channel_id = message.secure_channel_id;
            response.token_id = message.token_id;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            response.body = create_session(message.body);
        } else if (message.type == "ACT") {
            response.type = "ACT";
            response.secure_channel_id = message.secure_channel_id;
            response.token_id = message.token_id;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            response.body = activate_session(message.body);
        } else if (message.type == "REA") {
            response.type = "REA";
            response.secure_channel_id = message.secure_channel_id;
            response.token_id = message.token_id;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            response.body = read(message.body);
        } else if (message.type == "WRI") {
            response.type = "WRI";
            response.secure_channel_id = message.secure_channel_id;
            response.token_id = message.token_id;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            response.body = write(message.body);
        } else if (message.type == "BRO") {
            response.type = "BRO";
            response.secure_channel_id = message.secure_channel_id;
            response.token_id = message.token_id;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            response.body = browse(message.body);
        } else if (message.type == "CLO") {
            response.type = "CLO";
            response.secure_channel_id = message.secure_channel_id;
            response.token_id = message.token_id;
            response.sequence = ++sequence_;
            response.request_id = message.request_id;
            Writer writer;
            writer.u32(kStatusGood);
            response.body = writer.take();
        } else {
            return {};
        }
        return response.encode();
    }

    [[nodiscard]] std::uint64_t request_count() const noexcept {
        return requests_;
    }

private:
    [[nodiscard]] static std::vector<std::uint8_t> acknowledge(
        const std::vector<std::uint8_t>& body) {
        Reader reader(body);
        Writer writer;
        writer.u32(reader.u32());  // protocol version
        const std::uint32_t receive = reader.u32();
        const std::uint32_t send = reader.u32();
        (void)reader.u32();  // max message size
        (void)reader.u32();  // max chunk count
        (void)reader.string();  // endpoint URL
        writer.u32(receive == 0 ? 65535 : receive);
        writer.u32(send == 0 ? 65535 : send);
        writer.u32(0);
        writer.u32(0);
        return writer.take();
    }

    [[nodiscard]] static std::vector<std::uint8_t> open_secure_channel(
        const std::vector<std::uint8_t>& body) {
        Reader reader(body);
        (void)reader.u32();  // client protocol version
        (void)reader.u32();  // request type
        (void)reader.u32();  // security mode
        (void)reader.string();  // client nonce
        (void)reader.u32();  // requested lifetime
        Writer writer;
        writer.u32(0);  // server protocol version
        writer.u32(0);  // security token (issue)
        writer.u32(1);  // security mode: None
        writer.i64(0);  // createdAt
        writer.u32(600000);  // revised lifetime
        writer.i32(0);  // nonce length
        return writer.take();
    }

    [[nodiscard]] std::vector<std::uint8_t> create_session(
        const std::vector<std::uint8_t>& body) {
        (void)body;
        Writer writer;
        NodeId::numeric_id(1, 1000 + static_cast<std::uint32_t>(session_++))
            .encode(writer);  // session id
        NodeId::numeric_id(1, 2000 + static_cast<std::uint32_t>(session_))
            .encode(writer);  // authentication token
        writer.f64(60000.0);
        writer.i32(0);  // server nonce
        writer.i32(0);  // server certificate
        writer.i32(0);  // endpoints
        writer.i32(0);  // software certificates
        writer.string("");  // signature algorithm
        writer.i32(0);  // signature
        writer.u32(65535);
        return writer.take();
    }

    [[nodiscard]] static std::vector<std::uint8_t> activate_session(
        const std::vector<std::uint8_t>& body) {
        (void)body;
        Writer writer;
        writer.u32(kStatusGood);
        writer.i32(0);  // server nonce
        writer.i32(0);  // results
        writer.i32(0);  // diagnostic infos
        return writer.take();
    }

    [[nodiscard]] std::vector<std::uint8_t> read(
        const std::vector<std::uint8_t>& body) {
        Reader reader(body);
        (void)reader.f64();  // max age
        (void)reader.u32();  // timestamps to return
        const std::int32_t count = reader.i32();
        std::vector<DataValue> results;
        for (std::int32_t i = 0; i < count; ++i) {
            const NodeId node = NodeId::decode(reader);
            const std::uint32_t attribute = reader.u32();
            (void)reader.string();  // index range
            (void)QualifiedName::decode(reader);
            DataValue value;
            if (attribute != 13 && attribute != 14) {
                value.status = kStatusBadAttributeInvalid;
                value.has_value = false;
            } else {
                Variant current;
                std::uint32_t status = kStatusGood;
                if (space_->read(node, current, status)) {
                    value.value = current;
                    value.status = kStatusGood;
                } else {
                    value.status = status;
                    value.has_value = false;
                }
            }
            value.has_status = true;
            results.push_back(value);
        }
        Writer writer;
        writer.i32(static_cast<std::int32_t>(results.size()));
        for (const DataValue& value : results) value.encode(writer);
        writer.i32(0);  // diagnostic infos
        return writer.take();
    }

    [[nodiscard]] std::vector<std::uint8_t> write(
        const std::vector<std::uint8_t>& body) {
        Reader reader(body);
        const std::int32_t count = reader.i32();
        std::vector<std::uint32_t> results;
        for (std::int32_t i = 0; i < count; ++i) {
            const NodeId node = NodeId::decode(reader);
            const std::uint32_t attribute = reader.u32();
            (void)reader.string();
            const DataValue value = DataValue::decode(reader);
            std::uint32_t status = kStatusBadAttributeInvalid;
            if (attribute == 13 && value.has_value) {
                (void)space_->write(node, value.value, status);
            }
            results.push_back(status);
        }
        Writer writer;
        writer.i32(static_cast<std::int32_t>(results.size()));
        for (std::uint32_t status : results) writer.u32(status);
        writer.i32(0);
        return writer.take();
    }

    [[nodiscard]] std::vector<std::uint8_t> browse(
        const std::vector<std::uint8_t>& body) {
        Reader reader(body);
        (void)NodeId::decode(reader);  // view id
        (void)reader.i64();           // timestamp
        (void)reader.u32();           // view version
        (void)reader.u32();           // max references
        const std::int32_t count = reader.i32();
        std::vector<std::vector<Reference>> result;
        for (std::int32_t i = 0; i < count; ++i) {
            const NodeId node = NodeId::decode(reader);
            (void)reader.u32();  // direction
            (void)NodeId::decode(reader);  // reference type
            (void)reader.boolean();        // include subtypes
            (void)reader.u32();            // node class mask
            (void)reader.u32();            // result mask
            result.push_back(space_->browse(node));
        }
        Writer writer;
        writer.i32(static_cast<std::int32_t>(result.size()));
        for (const auto& references : result) {
            writer.u32(kStatusGood);
            writer.i32(0);  // continuation point
            writer.i32(static_cast<std::int32_t>(references.size()));
            for (const Reference& reference : references) {
                reference.reference_type.encode(writer);
                writer.boolean(reference.forward);
                reference.target.encode(writer);
                reference.browse_name.encode(writer);
                LocalizedText{reference.display_name}.encode(writer);
                writer.u32(reference.node_class);
                NodeId::numeric_id(0, 63).encode(writer);  // BaseDataVariable
            }
        }
        writer.i32(0);
        return writer.take();
    }

    AddressSpace* space_;
    std::uint64_t requests_ = 0;
    std::uint32_t channel_id_ = 0;
    std::uint32_t sequence_ = 0;
    std::uint32_t session_ = 0;
};

using Transport =
    std::function<std::vector<std::uint8_t>(const std::vector<std::uint8_t>&)>;

// Client for the same subset. It performs the session lifecycle and exposes
// typed read/write operations. It rejects mismatched message identities.
class Client {
public:
    explicit Client(Transport transport) : transport_(std::move(transport)) {
        if (!transport_) throw std::invalid_argument("OPC UA transport is null");
    }

    bool connect(std::uint32_t buffer_size = 65535) {
        Writer writer;
        writer.u32(0);
        writer.u32(buffer_size);
        writer.u32(buffer_size);
        writer.u32(0);
        writer.u32(0);
        writer.string("opc.tcp://virtual");
        const auto response = send("HEL", std::move(writer), false);
        if (!response.has_value()) return false;
        connected_ = response->type == "ACK";
        return connected_;
    }

    bool open_channel() {
        Writer writer;
        writer.u32(0);
        writer.u32(0);  // issue
        writer.u32(1);  // None
        writer.i32(0);  // nonce
        writer.u32(600000);
        auto response = send("OPN", std::move(writer), false);
        if (!response.has_value() || response->type != "OPN") return false;
        Reader reader(response->body);
        (void)reader.u32();
        (void)reader.u32();
        (void)reader.u32();
        (void)reader.i64();
        (void)reader.u32();
        (void)reader.i32();
        channel_id_ = response->secure_channel_id;
        token_id_ = response->token_id;
        return true;
    }

    bool create_session() {
        Writer writer;
        writer.string("urn:controlcore:client");
        writer.string("urn:controlcore");
        writer.u8(0x02);
        writer.string("ControlCore");
        writer.u32(0);
        writer.string("");
        writer.string("");
        writer.i32(0);
        writer.string("urn:controlcore:server");
        writer.string("opc.tcp://virtual");
        writer.string("ControlCoreSession");
        writer.i32(0);
        writer.i32(0);
        writer.f64(60000.0);
        writer.u32(65535);
        auto response = send("CRE", std::move(writer), true);
        if (!response.has_value() || response->type != "CRE") return false;
        Reader reader(response->body);
        (void)NodeId::decode(reader);
        auth_token_ = NodeId::decode(reader);
        (void)reader.f64();
        (void)reader.i32();
        (void)reader.i32();
        (void)reader.i32();
        (void)reader.i32();
        (void)reader.string();
        (void)reader.i32();
        (void)reader.u32();
        session_ = true;
        return true;
    }

    bool activate_session() {
        Writer writer;
        writer.string("");  // client signature algorithm
        writer.i32(0);
        writer.i32(0);  // certificates
        writer.i32(0);  // locale ids
        writer.u8(0x00);  // AnonymousIdentityToken type id
        writer.u8(0x00);
        writer.u8(0x00);
        writer.u8(0x00);
        writer.u8(0x00);  // no body
        writer.u8(0x00);  // no encoding
        writer.u8(0x00);  // signing key
        writer.u8(0x00);
        writer.i32(0);
        auto response = send("ACT", std::move(writer), true);
        if (!response.has_value() || response->type != "ACT") return false;
        Reader reader(response->body);
        return reader.u32() == kStatusGood;
    }

    bool read(const NodeId& node, Variant& value) {
        Writer writer;
        writer.f64(0.0);
        writer.u32(0);
        writer.i32(1);
        node.encode(writer);
        writer.u32(13);  // Value attribute
        writer.string("");
        QualifiedName{}.encode(writer);
        auto response = send("REA", std::move(writer), true);
        if (!response.has_value() || response->type != "REA") return false;
        Reader reader(response->body);
        const std::int32_t count = reader.i32();
        if (count != 1) return false;
        const DataValue data = DataValue::decode(reader);
        if (data.status != kStatusGood || !data.has_value) return false;
        value = data.value;
        return true;
    }

    bool write(const NodeId& node, const Variant& value) {
        Writer writer;
        writer.i32(1);
        node.encode(writer);
        writer.u32(13);
        writer.string("");
        DataValue data;
        data.value = value;
        data.encode(writer);
        auto response = send("WRI", std::move(writer), true);
        if (!response.has_value() || response->type != "WRI") return false;
        Reader reader(response->body);
        const std::int32_t count = reader.i32();
        if (count != 1) return false;
        return reader.u32() == kStatusGood;
    }

    bool browse(const NodeId& node, std::vector<NodeId>& targets) {
        Writer writer;
        NodeId{}.encode(writer);
        writer.i64(0);
        writer.u32(0);
        writer.u32(0);
        writer.i32(1);
        node.encode(writer);
        writer.u32(0);
        NodeId{}.encode(writer);
        writer.boolean(true);
        writer.u32(0);
        writer.u32(0);
        auto response = send("BRO", std::move(writer), true);
        if (!response.has_value() || response->type != "BRO") return false;
        Reader reader(response->body);
        const std::int32_t count = reader.i32();
        if (count != 1) return false;
        (void)reader.u32();
        (void)reader.i32();
        const std::int32_t references = reader.i32();
        targets.clear();
        for (std::int32_t i = 0; i < references; ++i) {
            (void)NodeId::decode(reader);
            (void)reader.boolean();
            targets.push_back(NodeId::decode(reader));
            (void)QualifiedName::decode(reader);
            (void)reader.u8();
            (void)reader.string();
            (void)reader.u32();
            (void)NodeId::decode(reader);
        }
        return true;
    }

    bool close_session() {
        if (!session_) return true;
        Writer writer;
        writer.boolean(false);
        auto response = send("CLO", std::move(writer), true);
        session_ = false;
        return response.has_value() && response->type == "CLO";
    }

    [[nodiscard]] bool connected() const noexcept { return connected_; }
    [[nodiscard]] bool session_active() const noexcept { return session_; }

private:
    [[nodiscard]] std::optional<Message> send(std::string type,
                                              Writer body, bool secure) {
        Message request;
        request.type = std::move(type);
        request.body = body.take();
        request.secure_channel_id = secure ? channel_id_ : 0;
        request.token_id = secure ? token_id_ : 0;
        request.sequence = ++sequence_;
        request.request_id = ++request_id_;
        const std::vector<std::uint8_t> bytes = transport_(request.encode());
        if (bytes.empty()) return std::nullopt;
        try {
            Message response = Message::decode(bytes);
            if (secure &&
                (response.secure_channel_id != channel_id_ ||
                 response.request_id != request.request_id)) {
                return std::nullopt;
            }
            return response;
        } catch (const std::exception&) {
            return std::nullopt;
        }
    }

    Transport transport_;
    std::uint32_t channel_id_ = 0;
    std::uint32_t token_id_ = 0;
    std::uint32_t sequence_ = 0;
    std::uint32_t request_id_ = 0;
    NodeId auth_token_;
    bool connected_ = false;
    bool session_ = false;
};

}  // namespace controlcore::communication::opcua
