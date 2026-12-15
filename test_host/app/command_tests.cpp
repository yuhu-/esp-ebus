// SPDX-License-Identifier: GPL-3.0-or-later
#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <ebus/data_types.hpp>
#include <ebus/detail/json_reader.hpp>
#include <ebus/detail/json_writer.hpp>

#include "app/command.hpp"
#include "app/command_manager.hpp"

using namespace ebus::detail;

TEST_CASE("Command fromJson roundtrip preserves fields", "[Command]") {
  std::string json =
      R"({"key":"01","name":"Outside_Temperature","read_cmd":"fe070009",)"
      R"("write_cmd":"","interval":0,"master":true,)"
      R"("fields":[{"name":"value","profile":"data2b_celsius",)"
      R"("position":1,"ha_profile":"sensor_temperature"}]})";

  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  REQUIRE(cmd.getKey() == "01");
  REQUIRE(cmd.getName() == "Outside_Temperature");
  REQUIRE(cmd.getActive() == false);
  REQUIRE(cmd.getFieldCount() == 1);
  REQUIRE(cmd.getFieldPosition(0) == 1);
  REQUIRE(cmd.getMaster() == true);
  REQUIRE(cmd.getFieldDatatype(0) == ebus::DataType::data2b);
  REQUIRE(cmd.getFieldDivider(0) == 1);
  REQUIRE(cmd.getFieldDigits(0) == 1);
  REQUIRE(std::string(cmd.getFieldUnit(0)) == "\u00b0C");
  REQUIRE(cmd.hasFieldHA(0) == true);
  REQUIRE(std::string(cmd.getFieldHAProfileName(0)) == "sensor_temperature");
}

TEST_CASE("Command fromTabular roundtrip preserves fields", "[Command]") {
  std::string json = R"(["01","Outside_Temperature","fe070009","",0,true,)"
                     R"([{"name":"value","profile":"data2b_celsius",)"
                     R"("position":1,"ha_profile":"sensor_temperature"}])";

  JsonReader reader(json);
  Command cmd = Command::fromTabular(reader);

  REQUIRE(cmd.getKey() == "01");
  REQUIRE(cmd.getName() == "Outside_Temperature");
  REQUIRE(cmd.getFieldCount() == 1);
  REQUIRE(cmd.getFieldDatatype(0) == ebus::DataType::data2b);
  REQUIRE(std::string(cmd.getFieldHAProfileName(0)) == "sensor_temperature");
}

TEST_CASE("Command evaluate accepts valid command", "[Command]") {
  std::string json =
      R"({"key":"01","name":"Outside_Temperature","read_cmd":"fe070009",)"
      R"("interval":0,"master":true,)"
      R"("fields":[{"name":"value","profile":"data2b_celsius",)"
      R"("position":1,"ha_profile":"sensor_temperature"}]})";

  JsonReader reader(json);
  std::string_view error = Command::evaluate(reader);
  REQUIRE(error.empty());
}

TEST_CASE("Command evaluate rejects missing key", "[Command]") {
  std::string json = R"({"name":"Outside_Temperature","read_cmd":"fe070009",)"
                     R"("interval":0,"master":true,)"
                     R"("fields":[{"name":"value","profile":"data2b_celsius",)"
                     R"("position":1,"ha_profile":"sensor_temperature"}]})";

  JsonReader reader(json);
  std::string_view error = Command::evaluate(reader);
  REQUIRE_FALSE(error.empty());
  REQUIRE(error.find("key") != std::string_view::npos);
}

TEST_CASE("Command evaluate rejects unknown profile", "[Command]") {
  std::string json =
      R"({"key":"01","name":"Outside_Temperature","read_cmd":"fe070009",)"
      R"("interval":0,)"
      R"("fields":[{"name":"value","profile":"invalid_profile",)"
      R"("position":1,"ha_profile":"sensor_temperature"}]})";

  JsonReader reader(json);
  std::string_view error = Command::evaluate(reader);
  REQUIRE_FALSE(error.empty());
}

TEST_CASE("Command evaluate rejects missing fields", "[Command]") {
  std::string json =
      R"({"key":"01","name":"Outside_Temperature","read_cmd":"fe070009",)"
      R"("interval":0})";

  JsonReader reader(json);
  std::string_view error = Command::evaluate(reader);
  REQUIRE_FALSE(error.empty());
  REQUIRE(error.find("fields") != std::string_view::npos);
}

TEST_CASE("Command evaluate rejects field overflow instead of truncating",
          "[Command]") {
  // One field past the limit: fromJson() would silently drop it in the
  // StaticVector, so evaluate() must reject the whole command.
  std::string fields;
  for (size_t i = 0; i <= command_types::max_fields; ++i) {
    if (i > 0) fields += ',';
    fields += R"({"name":"f)" + std::to_string(i) +
              R"(","profile":"uint16","position":)" + std::to_string(i + 1) +
              "}";
  }
  std::string json = R"({"key":"01","name":"Too_Many","read_cmd":"fe070009",)"
                     R"("interval":0,"master":true,"fields":[)" +
                     fields + "]}";

  JsonReader reader(json);
  std::string_view error = Command::evaluate(reader);
  REQUIRE_FALSE(error.empty());
  REQUIRE(error.find("Too many fields") != std::string_view::npos);
}

TEST_CASE("Command accepts a field count at the limit", "[Command]") {
  std::string fields;
  for (size_t i = 0; i < command_types::max_fields; ++i) {
    if (i > 0) fields += ',';
    fields += R"({"name":"f)" + std::to_string(i) +
              R"(","profile":"uint16","position":)" + std::to_string(i + 1) +
              "}";
  }
  std::string json = R"({"key":"01","name":"At_Limit","read_cmd":"fe070009",)"
                     R"("interval":0,"master":true,"fields":[)" +
                     fields + "]}";

  JsonReader reader(json);
  REQUIRE(Command::evaluate(reader).empty());

  JsonReader reader2(json);
  Command cmd = Command::fromJson(reader2);
  REQUIRE(cmd.getFieldCount() == command_types::max_fields);
}

TEST_CASE("Command field position is not nibble-masked", "[Command]") {
  // position is a byte offset (1..NN); masking with 0x0F silently turned
  // position 16 into 0.
  std::string json =
      R"({"key":"01","name":"Wide","read_cmd":"fe070009",)"
      R"("interval":0,"master":true,)"
      R"("fields":[{"name":"value","profile":"uint16","position":16}]})";

  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  REQUIRE(cmd.getFieldCount() == 1);
  REQUIRE(cmd.getFieldPosition(0) == 16);
}

TEST_CASE("Command toJson serializes fields", "[Command]") {
  std::string json =
      R"({"key":"01","name":"Test","read_cmd":"fe070009","write_cmd":"",)"
      R"("interval":60,"master":true,)"
      R"("fields":[{"name":"value","profile":"data2b_celsius",)"
      R"("position":1,"ha_profile":"sensor_temperature"}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  std::string out;
  ebus::detail::JsonWriter writer([&out](std::string_view s) { out += s; });
  {
    auto scope = writer.objectScope();
    writer.writeField("key", cmd.getKey());
    writer.writeField("name", cmd.getName());
    writer.writeHexField("read_cmd", cmd.getReadCmd());
    CommandManager command_manager;
    writer.writeHexField("write_cmd", cmd.getWriteCmd(command_manager));
    writer.writeField("interval", cmd.getInterval());

    {
      auto arr = writer.arrayScope("fields");
      for (size_t i = 0; i < cmd.getFieldCount(); i++) {
        auto field_obj = writer.objectScope();
        writer.writeField("name", cmd.getFieldName(i));
        writer.writeField("profile", cmd.getFieldProfile(i)
                                         ? cmd.getFieldProfile(i)->name
                                         : "");
        writer.writeField("position",
                          static_cast<uint32_t>(cmd.getFieldPosition(i)));
        writer.writeField("master", cmd.getMaster());
        writer.writeField("ha_profile", cmd.getFieldHAProfileName(i));
      }
    }
  }

  REQUIRE(out.find("\"key\":\"01\"") != std::string::npos);
  REQUIRE(out.find("\"name\":\"Test\"") != std::string::npos);
  REQUIRE(out.find("\"fields\"") != std::string::npos);
  REQUIRE(out.find("\"profile\":\"data2b_celsius\"") != std::string::npos);
  REQUIRE(out.find("\"position\":1") != std::string::npos);
  REQUIRE(out.find("\"master\":true") != std::string::npos);
  REQUIRE(out.find("\"ha_profile\":\"sensor_temperature\"") !=
          std::string::npos);
}

TEST_CASE("Command matches checks read_cmd at offset 1", "[Command]") {
  std::string json = R"({"key":"01","name":"Test","read_cmd":"fe070009",)"
                     R"("interval":0,"master":true,)"
                     R"("fields":[{"name":"value","profile":"uint8",)"
                     R"("position":1,"ha_profile":"sensor_temperature"}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  uint8_t bytes[] = {0x10, 0xfe, 0x07, 0x00, 0x09};
  ebus::ByteView master(bytes, 5);

  REQUIRE(cmd.matches(master) == true);
}

TEST_CASE("Command writeValuePayload formats single and multi fields flat",
          "[Command]") {
  SECTION("Single field") {
    std::string json = R"({"key":"09","name":"Buffer/Middle_Temperature",)"
                       R"("read_cmd":"08b50903290100","master":false,)"
                       R"("fields":[{"name":"middle_temperature",)"
                       R"("profile":"data2c_celsius","position":1,)"
                       R"("ha_profile":"sensor_temperature"}]})";
    JsonReader reader(json);
    Command cmd = Command::fromJson(reader);

    ebus::Sequence data;
    data.push_back(0x50);
    data.push_back(0x01);
    cmd.setData(ebus::ByteView(data));

    std::string out;
    ebus::detail::JsonWriter writer([&out](std::string_view s) { out += s; });
    {
      auto scope = writer.objectScope();
      cmd.writeValuePayload(writer);
    }

    REQUIRE(out.find("\"value\":") != std::string::npos);
    REQUIRE(out.find("\"middle_temperature\"") == std::string::npos);
  }

  SECTION("Multi field") {
    std::string json = R"({"key":"09","name":"Buffer/Middle_Temperature",)"
                       R"("read_cmd":"08b50903290100","master":false,)"
                       R"("fields":[{"name":"middle_temperature",)"
                       R"("profile":"data2c_celsius","position":1,)"
                       R"("ha_profile":"sensor_temperature"},)"
                       R"({"name":"state","profile":"uint8","position":3,)"
                       R"("ha_profile":"sensor_enum_state"}]})";
    JsonReader reader(json);
    Command cmd = Command::fromJson(reader);

    ebus::Sequence data;
    data.push_back(0x50);
    data.push_back(0x01);
    data.push_back(0x55);  // 85
    cmd.setData(ebus::ByteView(data));

    std::string out;
    ebus::detail::JsonWriter writer([&out](std::string_view s) { out += s; });
    {
      auto scope = writer.objectScope();
      cmd.writeValuePayload(writer);
    }

    REQUIRE(out.find("\"middle_temperature\":") != std::string::npos);
    REQUIRE(out.find("\"state\":85") != std::string::npos);
  }
}

TEST_CASE("Command getFieldPlain returns the unquoted value", "[Command]") {
  std::string json = R"({"key":"09","name":"Temp","read_cmd":"08b50903290100",)"
                     R"("master":false,"fields":[{"name":"t",)"
                     R"("profile":"data2c_celsius","position":1}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  ebus::Sequence data;
  data.push_back(0x50);
  data.push_back(0x01);
  cmd.setData(ebus::ByteView(data));

  const std::string plain = cmd.getFieldPlain(0);
  REQUIRE(!plain.empty());
  REQUIRE(plain.find('"') == std::string::npos);
  REQUIRE(plain.find('{') == std::string::npos);
}

TEST_CASE("Command getVectorFromString demands exact bytes", "[Command]") {
  std::string json =
      R"({"key":"t1","name":"HexTest","read_cmd":"080704","write_cmd":"",)"
      R"("interval":0,"master":false,)"
      R"("fields":[{"name":"h","profile":"hex2",)"
      R"("position":1,"ha_profile":""}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  REQUIRE(cmd.getFieldCount() == 1);

  // Exact: 4 hex chars -> 2 bytes.
  ebus::Sequence ok = cmd.getVectorFromString("abcd", 0);
  REQUIRE(ok.size() == 2);
  REQUIRE(ok[0] == 0xab);
  REQUIRE(ok[1] == 0xcd);

  // Short, odd-length, and non-hex are rejected, not padded or zero-filled.
  REQUIRE(cmd.getVectorFromString("ab", 0).empty());
  REQUIRE(cmd.getVectorFromString("abc", 0).empty());
  REQUIRE(cmd.getVectorFromString("zz", 0).empty());
  REQUIRE(cmd.getVectorFromString("0xab", 0).empty());
}

TEST_CASE("Command getVectorFromJson rejects garbage numerics", "[Command]") {
  std::string json =
      R"({"key":"01","name":"Outside_Temperature","read_cmd":"fe070009",)"
      R"("write_cmd":"","interval":0,"master":true,)"
      R"("fields":[{"name":"value","profile":"data2b_celsius",)"
      R"("position":1,"ha_profile":"sensor_temperature"}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  REQUIRE(cmd.getFieldCount() == 1);

  // Garbage must not become 0 (lenient toNum wrote it silently before).
  REQUIRE(cmd.getVectorFromJson(R"({"value":"abc"})").empty());
  REQUIRE(cmd.getVectorFromJson(R"({"value":"21.5abc"})").empty());
  // Genuine values still encode.
  REQUIRE(!cmd.getVectorFromJson(R"({"value":21.5})").empty());
}

TEST_CASE("Command raw flag parses and defaults false", "[Command]") {
  std::string json =
      R"({"key":"01","name":"T","read_cmd":"fe070009",)"
      R"("write_cmd":"","interval":0,"master":true,)"
      R"("fields":[{"name":"a","profile":"data2b_celsius","position":1,)"
      R"("raw":true},{"name":"b","profile":"data2b_celsius","position":2}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  REQUIRE(cmd.getFieldCount() == 2);
  REQUIRE(cmd.isFieldRaw(0) == true);
  REQUIRE(cmd.isFieldRaw(1) == false);
  REQUIRE(cmd.isFieldRaw(99) == false);
}

TEST_CASE("Command evaluate accepts raw boolean, rejects raw string",
          "[Command]") {
  std::string ok =
      R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
      R"("fields":[{"name":"a","profile":"data2b_celsius","position":1,)"
      R"("raw":true}]})";
  JsonReader r1(ok);
  REQUIRE(Command::evaluate(r1).empty());

  std::string bad =
      R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
      R"("fields":[{"name":"a","profile":"data2b_celsius","position":1,)"
      R"("raw":"yes"}]})";
  JsonReader r2(bad);
  REQUIRE_FALSE(Command::evaluate(r2).empty());
}

TEST_CASE("Weishaupt room writes reproduce captured 5023 telegrams",
          "[Command]") {
  struct Example {
    const char* destination;
    const char* parameter;
    double value;
    const char* expected;
  };
  const Example examples[] = {{"70", "0500", 21, "70502309600500d2005d010000"},
                              {"70", "0800", 16, "70502309e00800a0005d010000"},
                              {"f0", "0500", 17, "f0502309d00500aa005d010000"},
                              {"f0", "0800", 13, "f050230994080082005d010000"},
                              {"17", "0500", 25, "17502309c40500fa005d010000"},
                              {"17", "0800", 19, "17502309cc0800be005d010000"}};
  for (const auto& ex : examples) {
    std::string json =
        std::string(
            R"({"key":"room_test","name":"Room","read_cmd":"75502203700500","write_cmd":")") +
        ex.destination + "50230900" + ex.parameter +
        R"(","write_encoding":"weishaupt","interval":60,"master":false,"fields":[{"name":"value","profile":"int16_celsius_div10","position":1,"min":5,"max":30}]})";
    JsonReader reader(json);
    Command cmd = Command::fromJson(reader);
    auto value = cmd.getVectorFromValue(std::to_string(ex.value));
    REQUIRE(value.size() == 2);
    auto frame = cmd.buildWriteSequence(command_manager, value);
    std::string hex;
    const char* digits = "0123456789abcdef";
    for (auto byte : frame) {
      hex += digits[byte >> 4];
      hex += digits[byte & 15];
    }
    REQUIRE(hex == ex.expected);
    REQUIRE(cmd.getVectorFromValue("31").empty());
    REQUIRE(cmd.getVectorFromValue("4").empty());
  }
}

TEST_CASE("Standard writes preserve bytes even for a 5023 prefix",
          "[Command]") {
  const char* prefixes[] = {"50b509040e3300", "70502309ab0500"};
  for (auto prefix : prefixes) {
    std::string json =
        std::string(
            R"({"key":"legacy","name":"Legacy","read_cmd":"085003019e","write_cmd":")") +
        prefix +
        R"(","interval":60,"master":false,"fields":[{"name":"value","profile":"uint16","position":1}]})";
    JsonReader reader(json);
    Command cmd = Command::fromJson(reader);
    REQUIRE(cmd.getWriteEncoding() == command_types::Encoding::simple);
    const uint8_t value[] = {0xaa, 0x00};
    auto frame =
        cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 2));
    auto expected = ebus::makeSequence(cmd.getWriteCmd(command_manager));
    expected.append(ebus::makeSequence(ebus::ByteView(value, 2)));
    REQUIRE(frame == expected);
  }
}

TEST_CASE("Malformed opted-in writes are rejected", "[Command]") {
  const std::string json = R"({
  "key": "badwrite",
  "name": "Bad",
  "read_cmd": "085003019e",
  "write_cmd": "70502308ab0500",
  "write_encoding": "weishaupt",
  "fields": [
    {
      "name": "value",
      "profile": "uint16",
      "position": 1
    }
  ]
})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  const uint8_t value[] = {0xaa, 0x00};
  REQUIRE(cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 2))
              .empty());
  REQUIRE(cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 1))
              .empty());
  const uint8_t valid_prefix[] = {0x70, 0x50, 0x23, 9, 0, 5, 0};
  PollSequence prefix;
  prefix.assign(ebus::ByteView(valid_prefix, 7));
  cmd.setWriteCmd(std::move(prefix), command_manager);
  REQUIRE(cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 1))
              .empty());
}

TEST_CASE("Write types reject unknown names and non-strings", "[Command]") {
  const char* settings[] = {
      R"("write_encoding":"other")", R"("write_encoding":true)",
      R"("write_encoding":false)",   R"("write_encoding":null)",
      R"("write_encoding":1)",       R"("write_encoding":"default")"};
  for (auto setting : settings) {
    const std::string json =
        std::string(
            R"({"key":"type","name":"Type","read_cmd":"085003019e","write_cmd":"70502309000500",)") +
        setting +
        R"(,"fields":[{"name":"value","profile":"uint16","position":1}]})";
    JsonReader reader(json);
    REQUIRE_FALSE(Command::evaluate(reader).empty());
    JsonReader direct_reader(json);
    Command cmd = Command::fromJson(direct_reader);
    const uint8_t value[] = {0xd2, 0};
    REQUIRE(cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 2))
                .empty());
  }
}

TEST_CASE("Command evaluate rejects write_type unless legacy is allowed",
          "[Command]") {
  const std::string json =
      R"({"key":"01","name":"T","read_cmd":"085003019e",)"
      R"("write_cmd":"70502309000500","interval":0,"master":false,)"
      R"("write_type":"weishaupt","fields":[{"name":"value",)"
      R"("profile":"uint16","position":1}]})";
  // The strict form (used by the API) flags the retired key.
  JsonReader strict_reader(json);
  std::string_view strict_error = Command::evaluate(strict_reader);
  REQUIRE_FALSE(strict_error.empty());
  REQUIRE(strict_error.find("write_type") != std::string_view::npos);
  // The persistence loader opts in and reports the legacy key so the
  // stored file can be rewritten once.
  JsonReader legacy_reader(json);
  bool used_legacy = false;
  std::string_view error = Command::evaluate(legacy_reader, true, &used_legacy);
  REQUIRE(error.empty());
  REQUIRE(used_legacy);
  // fromJson keeps parsing the legacy key for stored files.
  JsonReader direct_reader(json);
  Command cmd = Command::fromJson(direct_reader);
  REQUIRE(cmd.getWriteEncoding() == command_types::Encoding::weishaupt);
  // write_encoding itself stays accepted by both forms.
  const std::string renamed =
      R"({"key":"01","name":"T","read_cmd":"085003019e",)"
      R"("write_cmd":"70502309000500","interval":0,"master":false,)"
      R"("write_encoding":"weishaupt","fields":[{"name":"value",)"
      R"("profile":"uint16","position":1}]})";
  JsonReader renamed_reader(renamed);
  REQUIRE(Command::evaluate(renamed_reader).empty());
  bool renamed_legacy = false;
  JsonReader renamed_legacy_reader(renamed);
  REQUIRE(
      Command::evaluate(renamed_legacy_reader, false, &renamed_legacy).empty());
  REQUIRE_FALSE(renamed_legacy);
}

TEST_CASE("Explicit simple writes preserve the existing bytes", "[Command]") {
  const std::string json = R"({
  "key": "simple_type",
  "name": "Simple",
  "read_cmd": "085003019e",
  "write_cmd": "70502309ab0500",
  "write_encoding": "simple",
  "fields": [
    {
      "name": "value",
      "profile": "uint16",
      "position": 1
    }
  ]
})";
  JsonReader validation(json);
  REQUIRE(Command::evaluate(validation).empty());
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  REQUIRE(cmd.getWriteEncoding() == command_types::Encoding::simple);
  const uint8_t value[] = {0xaa, 0};
  auto expected = ebus::makeSequence(cmd.getWriteCmd(command_manager));
  expected.append(ebus::makeSequence(ebus::ByteView(value, 2)));
  REQUIRE(cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 2)) ==
          expected);
}

TEST_CASE("Command multi-field object write encodes every field", "[Command]") {
  const std::string json = R"({
  "key": "mf",
  "name": "MF",
  "read_cmd": "50030100",
  "write_cmd": "50b509020400",
  "interval": 0,
  "master": false,
  "fields": [
    {"name": "a", "profile": "uint8", "position": 1, "ha_profile": ""},
    {"name": "b", "profile": "uint16", "position": 2, "ha_profile": ""}
  ]
})";
  JsonReader validation(json);
  REQUIRE(Command::evaluate(validation).empty());
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);
  REQUIRE(cmd.getFieldCount() == 2);

  // Keys may arrive in any order; bytes follow position order. eBUS
  // multi-byte integers are little-endian: 258 = 0x0102 -> 02 01.
  auto v = cmd.getVectorFromValue(R"({"b":258,"a":7})");
  REQUIRE(v.size() == 3);
  REQUIRE(v[0] == 0x07);
  REQUIRE(v[1] == 0x02);
  REQUIRE(v[2] == 0x01);

  // Incomplete payload: rejected whole, never partially encoded.
  REQUIRE(cmd.getVectorFromValue(R"({"a":7})").empty());
  // Unknown key: rejected.
  REQUIRE(cmd.getVectorFromValue(R"({"a":7,"b":1,"zz":9})").empty());
  // Scalar on a multi-field command: rejected (would truncate the wire
  // payload to field 0).
  REQUIRE(cmd.getVectorFromValue("7").empty());
  // Duplicate key: rejected.
  REQUIRE(cmd.getVectorFromValue(R"({"a":7,"a":9,"b":1})").empty());
  // Bad value for a field: rejected.
  REQUIRE(cmd.getVectorFromValue(R"({"a":7,"b":"nope"})").empty());
  REQUIRE(cmd.getVectorFromValue(R"({"a":7,"b":null})").empty());
}

TEST_CASE("Command multi-field write auto-pads ign fillers", "[Command]") {
  const std::string json = R"({
  "key": "ignmf",
  "name": "IgnMF",
  "read_cmd": "50030100",
  "write_cmd": "50b509020400",
  "interval": 0,
  "master": false,
  "fields": [
    {"name": "value", "profile": "uint8", "position": 1, "ha_profile": ""},
    {"name": "ign", "profile": "char1", "position": 2, "ha_profile": ""},
    {"name": "ign_1", "profile": "char1", "position": 3, "ha_profile": ""},
    {"name": "tail", "profile": "uint8", "position": 4, "ha_profile": ""}
  ]
})";
  JsonReader validation(json);
  REQUIRE(Command::evaluate(validation).empty());
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  // ign / ign_* are omitted by the client and padded with zero bytes of
  // the datatype width (char1 filler -> 0x00), keeping positions right.
  auto v = cmd.getVectorFromValue(R"({"value":5,"tail":9})");
  REQUIRE(v.size() == 4);
  REQUIRE(v[0] == 5);
  REQUIRE(v[1] == 0);
  REQUIRE(v[2] == 0);
  REQUIRE(v[3] == 9);

  // Explicit filler values are honoured when provided (char1 takes the
  // character itself, not a number).
  auto v2 =
      cmd.getVectorFromValue(R"({"value":5,"ign":"A","ign_1":"B","tail":9})");
  REQUIRE(v2.size() == 4);
  REQUIRE(v2[1] == 'A');
  REQUIRE(v2[2] == 'B');

  // Missing non-filler field still rejects.
  REQUIRE(cmd.getVectorFromValue(R"({"value":5})").empty());
}

TEST_CASE("Command single-field accepts scalar and object forms", "[Command]") {
  const std::string json = R"({
  "key": "sf",
  "name": "SF",
  "read_cmd": "50030100",
  "write_cmd": "50b509020400",
  "interval": 0,
  "master": false,
  "fields": [
    {"name": "value", "profile": "uint8", "position": 1, "ha_profile": ""}
  ]
})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  auto scalar = cmd.getVectorFromValue("5");
  REQUIRE(scalar.size() == 1);
  REQUIRE(scalar[0] == 5);

  auto object = cmd.getVectorFromValue(R"({"value":6})");
  REQUIRE(object.size() == 1);
  REQUIRE(object[0] == 6);

  // Unknown key in the object form still rejects.
  REQUIRE(cmd.getVectorFromValue(R"({"other":6})").empty());
}

TEST_CASE("Tabular write types reject boolean and unknown values",
          "[Command]") {
  const char* types[] = {"true", "false", "\"other\""};
  for (auto type : types) {
    std::string row =
        std::string(
            R"(["tab_type","Type","75502203700500","70502309000500",60,false,[{"name":"value","profile":"uint16","position":1}],)") +
        type + "]";
    JsonReader reader(row);
    Command cmd = Command::fromTabular(reader);
    REQUIRE(cmd.getWriteEncoding() == command_types::Encoding::invalid);
    const uint8_t value[] = {0xd2, 0};
    REQUIRE(cmd.buildWriteSequence(command_manager, ebus::ByteView(value, 2))
                .empty());
  }
}

TEST_CASE("Command builds fieldless write without a value", "[Command]") {
  std::string json =
      R"({"key":"stop","name":"Ioteststop","write_cmd":"08b5060101",)"
      R"("interval":0,"master":false,"fields":[]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  REQUIRE(cmd.getFieldCount() == 0);
  REQUIRE(cmd.canWriteWithoutValue());

  // The stored write prefix is emitted as-is when no value is given.
  ebus::Sequence seq = cmd.buildWriteSequence(command_manager, {});
  const uint8_t expect[] = {0x08, 0xb5, 0x06, 0x01, 0x01};
  REQUIRE(seq.size() == sizeof(expect));
  for (size_t i = 0; i < sizeof(expect); i++) REQUIRE(seq[i] == expect[i]);
}

TEST_CASE("Command bits map parses and expands payload per bit", "[Command]") {
  std::string json =
      R"({"key":"01","name":"HCMODE","read_cmd":"b5090103","master":false,)"
      R"("fields":[{"name":"hcmode","profile":"uint8","position":1,)"
      R"("ha_profile":"binary_sensor","bits":{"bi":0,"bi_1":1,"bi_2":2}}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  REQUIRE(cmd.hasFieldBits(0));
  REQUIRE(cmd.getFieldBitCount(0) == 3);
  REQUIRE(cmd.getFieldBitName(0, 0) == "bi");
  REQUIRE(cmd.getFieldBitName(0, 1) == "bi_1");
  REQUIRE(cmd.getFieldBitName(0, 2) == "bi_2");

  ebus::Sequence data;
  data.push_back(0x05);  // bits 0 and 2 set
  cmd.setData(ebus::ByteView(data));

  std::string out;
  ebus::detail::JsonWriter writer([&out](std::string_view s) { out += s; });
  {
    auto scope = writer.objectScope();
    cmd.writeValuePayload(writer);
  }

  // One key per bit, no whole-byte key.
  REQUIRE(out.find("\"bi\":1") != std::string::npos);
  REQUIRE(out.find("\"bi_1\":0") != std::string::npos);
  REQUIRE(out.find("\"bi_2\":1") != std::string::npos);
  REQUIRE(out.find("\"hcmode\"") == std::string::npos);
  REQUIRE(out.find("\"value\"") == std::string::npos);

  // getValueJson expands too (single-field bits is never a bare scalar).
  std::string value_out;
  ebus::detail::JsonWriter vwriter(
      [&value_out](std::string_view s) { value_out += s; });
  cmd.getValueJson(vwriter);
  REQUIRE(value_out.find("\"bi\":1") != std::string::npos);
}

TEST_CASE("Command evaluate rejects malformed bits maps", "[Command]") {
  SECTION("Non-object bits") {
    std::string json =
        R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
        R"("master":true,"fields":[{"name":"v","profile":"uint8",)"
        R"("position":1,"ha_profile":"binary_sensor","bits":"nope"}]})";
    JsonReader reader(json);
    std::string_view error = Command::evaluate(reader);
    REQUIRE_FALSE(error.empty());
    REQUIRE(error.find("bits") != std::string_view::npos);
  }

  SECTION("Non-dense bit indices") {
    std::string json =
        R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
        R"("master":true,"fields":[{"name":"v","profile":"uint8",)"
        R"("position":1,"ha_profile":"binary_sensor",)"
        R"("bits":{"bi":0,"bi_2":2}}]})";
    JsonReader reader(json);
    std::string_view error = Command::evaluate(reader);
    REQUIRE_FALSE(error.empty());
  }

  SECTION("More than 8 bits") {
    std::string json =
        R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
        R"("master":true,"fields":[{"name":"v","profile":"uint8",)"
        R"("position":1,"ha_profile":"binary_sensor","bits":{)";
    for (int i = 0; i < 9; ++i) {
      if (i) json += ",";
      json += "\"b" + std::to_string(i) + "\":" + std::to_string(i);
    }
    json += "}}]}";
    JsonReader reader(json);
    std::string_view error = Command::evaluate(reader);
    REQUIRE_FALSE(error.empty());
  }
}

TEST_CASE("Command buildReadCmd copies the stored read telegram", "[Command]") {
  std::string json =
      R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
      R"("master":true,"fields":[{"name":"v","profile":"uint8","position":1,)"
      R"("ha_profile":""}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  uint8_t buf[ebus::detail::SequenceLimits::poll_capacity];
  const size_t len = cmd.buildReadCmd(buf, sizeof(buf));
  const uint8_t expect[] = {0xfe, 0x07, 0x00, 0x09};
  REQUIRE(len == sizeof(expect));
  for (size_t i = 0; i < len; i++) REQUIRE(buf[i] == expect[i]);

  // A buffer that cannot hold the telegram and a null buffer both mean
  // "cannot build" (0), never a partial copy.
  REQUIRE(cmd.buildReadCmd(buf, len - 1) == 0);
  REQUIRE(cmd.buildReadCmd(nullptr, sizeof(buf)) == 0);
}

TEST_CASE("Command buildWriteCmd prepends the stored write prefix",
          "[Command]") {
  const std::string json = R"({
  "key": "simple_type",
  "name": "Simple",
  "read_cmd": "085003019e",
  "write_cmd": "70502309ab0500",
  "write_encoding": "simple",
  "fields": [
    {
      "name": "value",
      "profile": "uint16",
      "position": 1
    }
  ]
})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  const uint8_t value[] = {0xaa, 0};
  auto expected = ebus::makeSequence(cmd.getWriteCmd(command_manager));
  expected.append(ebus::makeSequence(ebus::ByteView(value, 2)));
  REQUIRE(cmd.buildWriteCmd(command_manager, ebus::ByteView(value, 2)) ==
          expected);
}

TEST_CASE("Command buildWriteCmd is empty for read-only command", "[Command]") {
  std::string json =
      R"({"key":"01","name":"T","read_cmd":"fe070009","interval":0,)"
      R"("master":true,"fields":[{"name":"v","profile":"uint8","position":1,)"
      R"("ha_profile":""}]})";
  JsonReader reader(json);
  Command cmd = Command::fromJson(reader);

  REQUIRE(cmd.hasWriteCmd() == false);
  uint8_t vb[] = {0xaa};
  REQUIRE(cmd.buildWriteCmd(command_manager, ebus::ByteView(vb, 1)).empty());
}
