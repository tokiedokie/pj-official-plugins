#pragma once

#include <array>
#include <cstddef>
#include <nlohmann/json.hpp>
#include <pj_base/time_math.hpp>
#include <pj_plugins/sdk/dialog_plugin_typed.hpp>
#include <pj_plugins/sdk/parser_array_policy.hpp>
#include <pj_plugins/sdk/widget_data.hpp>
#include <string>
#include <string_view>
#include <vector>

#include "json_manifest.hpp"
#include "json_parser_options_ui.hpp"

namespace {

/// Name of the embedded timestamp field; an empty or blank name means the
/// default, since the parser needs a concrete key to look up.
std::string timestampFieldNameOrDefault(std::string_view name) {
  const auto first = name.find_first_not_of(" \t\r\n");
  if (first == std::string_view::npos) {
    return "timestamp";
  }
  const auto last = name.find_last_not_of(" \t\r\n");
  return std::string(name.substr(first, last - first + 1));
}

struct TimestampUnitOption {
  std::string_view name;
  std::string_view label;
  PJ::TimeUnit unit;
};

constexpr std::array kTimestampUnits{
    TimestampUnitOption{"s", "Seconds (s)", PJ::TimeUnit::kSeconds},
    TimestampUnitOption{"ms", "Milliseconds (ms)", PJ::TimeUnit::kMilliseconds},
    TimestampUnitOption{"us", "Microseconds (µs)", PJ::TimeUnit::kMicroseconds},
    TimestampUnitOption{"ns", "Nanoseconds (ns)", PJ::TimeUnit::kNanoseconds},
};

std::size_t timestampUnitIndex(const nlohmann::json& cfg) {
  const auto unit = cfg.find("timestamp_unit");
  if (unit != cfg.end() && unit->is_string()) {
    const auto& name = unit->get_ref<const std::string&>();
    for (std::size_t index = 0; index < kTimestampUnits.size(); ++index) {
      if (kTimestampUnits[index].name == name) {
        return index;
      }
    }
  }
  return 0;
}

/// Options dialog of the JSON parser.
class JsonParserDialog : public PJ::DialogPluginTyped {
  using PJ::DialogPluginTyped::onValueChanged;

 public:
  std::string manifest() const override {
    return kJsonManifest;
  }

  std::string ui_content() const override {
    return kJsonParserOptionsUi;
  }

  std::string widget_data() override {
    PJ::WidgetData wd;

    wd.setValue("spinBoxArraySize", static_cast<int>(array_limit_.max_size));
    wd.setChecked("radioMaxClamp", array_limit_.clamp());
    wd.setChecked("radioMaxDiscard", !array_limit_.clamp());

    wd.setChecked("checkBoxUseEmbeddedTimestamp", use_embedded_timestamp_);
    wd.setText("lineEditTimestampField", timestamp_field_name_);
    wd.setEnabled("lineEditTimestampField", use_embedded_timestamp_);
    wd.setEnabled("labelTimestampField", use_embedded_timestamp_);
    std::vector<std::string> timestamp_unit_labels;
    for (const auto& option : kTimestampUnits) {
      timestamp_unit_labels.emplace_back(option.label);
    }
    wd.setItems("comboBoxTimestampUnit", timestamp_unit_labels);
    wd.setCurrentIndex("comboBoxTimestampUnit", static_cast<int>(timestamp_unit_index_));
    wd.setEnabled("comboBoxTimestampUnit", use_embedded_timestamp_);
    wd.setEnabled("labelTimestampUnit", use_embedded_timestamp_);

    wd.setChecked("checkBoxLabelKeyedArrays", label_keyed_arrays_);
    return wd.toJson();
  }

  bool onValueChanged(std::string_view widget_name, int value) override {
    if (widget_name == "spinBoxArraySize") {
      array_limit_.max_size = static_cast<uint32_t>(value);
    }
    return false;
  }

  bool onIndexChanged(std::string_view widget_name, int index) override {
    if (widget_name == "comboBoxTimestampUnit" && index >= 0 && index < static_cast<int>(kTimestampUnits.size())) {
      timestamp_unit_index_ = static_cast<std::size_t>(index);
    }
    return false;
  }

  bool onToggled(std::string_view widget_name, bool checked) override {
    if (widget_name == "checkBoxUseEmbeddedTimestamp") {
      use_embedded_timestamp_ = checked;
      return true;  // refresh the timestamp settings
    }
    if (widget_name == "checkBoxLabelKeyedArrays") {
      label_keyed_arrays_ = checked;
      return false;
    }
    if (checked && widget_name == "radioMaxClamp") {
      array_limit_.policy = PJ::sdk::ArrayPolicy::kClamp;
      return false;
    }
    if (checked && widget_name == "radioMaxDiscard") {
      array_limit_.policy = PJ::sdk::ArrayPolicy::kSkip;
      return false;
    }
    return false;
  }

  bool onTextChanged(std::string_view widget_name, std::string_view text) override {
    if (widget_name == "lineEditTimestampField") {
      timestamp_field_name_ = timestampFieldNameOrDefault(text);
    }
    return false;
  }

  std::string saveConfig() const override {
    nlohmann::json cfg;
    cfg["use_embedded_timestamp"] = use_embedded_timestamp_;
    cfg["timestamp_field_name"] = timestamp_field_name_;
    cfg["timestamp_unit"] = kTimestampUnits[timestamp_unit_index_].name;
    cfg["label_keyed_arrays"] = label_keyed_arrays_;
    PJ::sdk::arrayLimitToJson(cfg, array_limit_);
    return cfg.dump();
  }

  bool loadConfig(std::string_view config_json) override {
    auto cfg = nlohmann::json::parse(config_json, nullptr, false);
    if (cfg.is_discarded()) {
      return false;
    }
    use_embedded_timestamp_ = cfg.value("use_embedded_timestamp", false);
    timestamp_field_name_ = timestampFieldNameOrDefault(cfg.value("timestamp_field_name", std::string{}));
    timestamp_unit_index_ = timestampUnitIndex(cfg);
    label_keyed_arrays_ = cfg.value("label_keyed_arrays", false);
    array_limit_ = PJ::sdk::arrayLimitFromJson(cfg);
    return true;
  }

 private:
  PJ::sdk::ArrayLimit array_limit_;
  bool use_embedded_timestamp_ = false;
  bool label_keyed_arrays_ = false;
  std::string timestamp_field_name_ = "timestamp";
  std::size_t timestamp_unit_index_ = 0;
};

}  // namespace
