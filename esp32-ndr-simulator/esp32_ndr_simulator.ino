/*
  Non-clinical NDR mapping simulator

  This is an educational bench instrument inspired by the patent's
  voltage/current/electrode concepts. It has no output stage and must not be
  connected to a patient or used to control a cardiac implant.

  Connect:
    - voltage-divider input to GPIO34
    - shunt-voltage input to GPIO35
  Use isolated, low-voltage bench sources only. Never connect this project to
  mains power or biological tissue.
*/

#include <Arduino.h>
#include <math.h>

namespace config {
constexpr uint8_t kVoltageAdcPin = 34;
constexpr uint8_t kShuntAdcPin = 35;
constexpr float kAdcReferenceVolts = 3.3f;
constexpr uint16_t kAdcMax = 4095;

// Bench calibration values. Adjust these after measuring the voltage divider
// and shunt resistor with a calibrated instrument.
constexpr float kVoltageDividerGain = 1.0f;
constexpr float kShuntResistanceOhms = 1000.0f;

constexpr uint32_t kDefaultSampleIntervalMs = 100;
constexpr size_t kViHistorySize = 32;
constexpr float kNegativeTolerance = 1.0e-6f;
}

enum class Mode : uint8_t {
  Unipolar,
  Bipolar,
};

struct Sample {
  float voltage;
  float current;
};

class NdrMapper {
 public:
  NdrMapper() : mode_(Mode::Unipolar), resistor_ohms_(1000.0f),
                selected_sensor_electrode_(1), selected_resistor_electrode_(1),
                interval_ms_(config::kDefaultSampleIntervalMs),
                history_count_(0), history_next_(0),
                last_publish_ms_(0) {}

  void begin() {
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
  }

  void setMode(Mode mode) {
    mode_ = mode;
  }

  void setVirtualResistor(float ohms) {
    if (ohms < 0.1f) ohms = 0.1f;
    if (ohms > 2000000.0f) ohms = 2000000.0f;
    resistor_ohms_ = ohms;
  }

  void setElectrodes(uint8_t sensor_electrode, uint8_t resistor_electrode) {
    selected_sensor_electrode_ = constrain(sensor_electrode, 1, 20);
    selected_resistor_electrode_ = constrain(resistor_electrode, 1, 20);
  }

  void setInterval(uint32_t milliseconds) {
    interval_ms_ = constrain(milliseconds, 10U, 60000U);
  }

  void update() {
    const uint32_t now = millis();
    if (now - last_publish_ms_ < interval_ms_) return;
    last_publish_ms_ = now;

    const float voltage = readVoltage();
    const float current = readCurrent();
    addSample({voltage, current});

    const float differential_resistance = estimateDifferentialResistance();
    const bool is_ndr = differential_resistance < -config::kNegativeTolerance;

    Serial.print("STATE ");
    Serial.print(mode_ == Mode::Unipolar ? "UNIPOLAR" : "BIPOLAR");
    Serial.print(" V=");
    Serial.print(voltage, 6);
    Serial.print(" I=");
    Serial.print(current, 9);
    Serial.print(" dR=");
    Serial.print(differential_resistance, 6);
    Serial.print(" OHM virtualR=");
    Serial.print(resistor_ohms_, 3);
    Serial.print(" sensorE=");
    Serial.print(selected_sensor_electrode_);
    Serial.print(" returnE=");
    Serial.print(selected_resistor_electrode_);
    Serial.print(" NDR=");
    Serial.println(is_ndr ? "YES" : "NO");
  }

  void printStatus() const {
    Serial.print("MODE=");
    Serial.print(mode_ == Mode::Unipolar ? "UNIPOLAR" : "BIPOLAR");
    Serial.print(" VIRTUAL_RESISTOR_OHM=");
    Serial.print(resistor_ohms_, 3);
    Serial.print(" SENSOR_ELECTRODE=");
    Serial.print(selected_sensor_electrode_);
    Serial.print(" RETURN_ELECTRODE=");
    Serial.print(selected_resistor_electrode_);
    Serial.print(" INTERVAL_MS=");
    Serial.println(interval_ms_);
  }

 private:
  float adcToVolts(uint16_t adc_value) const {
    return (static_cast<float>(adc_value) / config::kAdcMax) *
           config::kAdcReferenceVolts;
  }

  float readVoltage() const {
    const uint16_t raw = analogRead(config::kVoltageAdcPin);
    return adcToVolts(raw) * config::kVoltageDividerGain;
  }

  float readCurrent() const {
    // For a virtual bench shunt: I = V_shunt / R_shunt.
    const uint16_t raw = analogRead(config::kShuntAdcPin);
    const float shunt_voltage = adcToVolts(raw);
    return shunt_voltage / config::kShuntResistanceOhms;
  }

  void addSample(const Sample& sample) {
    history_[history_next_] = sample;
    history_next_ = (history_next_ + 1) % config::kViHistorySize;
    if (history_count_ < config::kViHistorySize) ++history_count_;
  }

  float estimateDifferentialResistance() const {
    if (history_count_ < 2) return 0.0f;

    const size_t newest = (history_next_ + config::kViHistorySize - 1) %
                          config::kViHistorySize;
    const size_t previous = (history_next_ + config::kViHistorySize - 2) %
                            config::kViHistorySize;

    const float delta_voltage = history_[newest].voltage -
                                history_[previous].voltage;
    const float delta_current = history_[newest].current -
                                history_[previous].current;

    if (fabs(delta_current) < 1.0e-12f) return 0.0f;
    return delta_voltage / delta_current;
  }

  Mode mode_;
  float resistor_ohms_;
  uint8_t selected_sensor_electrode_;
  uint8_t selected_resistor_electrode_;
  uint32_t interval_ms_;
  uint32_t last_publish_ms_;
  size_t history_count_;
  size_t history_next_;
  Sample history_[config::kViHistorySize];
};

NdrMapper mapper;

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  status");
  Serial.println("  demo [4..100]");
  Serial.println("  mode uni | mode bi");
  Serial.println("  resistor <0.1..2000000>");
  Serial.println("  electrodes <sensor1..20> <return1..20>");
  Serial.println("  interval <10..60000_ms>");
  Serial.println("  help");
}

void runSimulationDemo(size_t sample_count) {
  sample_count = constrain(sample_count, 4U, 100U);
  Serial.println("SIMULATION ONLY: hypothetical values; no hardware outputs");
  Serial.println("sample,time_ms,voltage_V,current_A,dR_ohm,NDR");

  Sample previous = {0.0f, 0.0f};
  for (size_t index = 0; index < sample_count; ++index) {
    const float phase = (2.0f * PI * index) / sample_count;
    const Sample sample = {
      1.2f + 0.4f * sinf(phase),
      0.002f - 0.0008f * sinf(phase)
    };

    float differential_resistance = 0.0f;
    if (index > 0) {
      const float delta_current = sample.current - previous.current;
      if (fabsf(delta_current) >= 1.0e-12f) {
        differential_resistance = (sample.voltage - previous.voltage) /
                                  delta_current;
      }
    }

    Serial.print(index);
    Serial.print(',');
    Serial.print(index * 20);
    Serial.print(',');
    Serial.print(sample.voltage, 6);
    Serial.print(',');
    Serial.print(sample.current, 9);
    Serial.print(',');
    Serial.print(differential_resistance, 3);
    Serial.print(',');
    Serial.println(differential_resistance <
                           -config::kNegativeTolerance ? "YES" : "NO");
    previous = sample;
  }
  Serial.println("END SIMULATION");
}

void handleSerial() {
  if (!Serial.available()) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();

  if (command == "status") {
    mapper.printStatus();
  } else if (command == "help") {
    printHelp();
  } else if (command == "demo") {
    runSimulationDemo(16);
  } else if (command.startsWith("demo ")) {
    const long requested = command.substring(5).toInt();
    if (requested < 4 || requested > 100) {
      Serial.println("ERROR demo sample count must be 4..100");
    } else {
      runSimulationDemo(static_cast<size_t>(requested));
    }
  } else if (command == "mode uni") {
    mapper.setMode(Mode::Unipolar);
  } else if (command == "mode bi") {
    mapper.setMode(Mode::Bipolar);
  } else if (command.startsWith("resistor ")) {
    const float value = command.substring(9).toFloat();
    if (value > 0.0f) {
      mapper.setVirtualResistor(value);
    } else {
      Serial.println("ERROR resistor must be positive");
    }
  } else if (command.startsWith("electrodes ")) {
    String args = command.substring(11);
    args.trim();
    const int separator = args.indexOf(' ');
    if (separator > 0) {
      const uint8_t sensor = args.substring(0, separator).toInt();
      const uint8_t return_electrode = args.substring(separator + 1).toInt();
      mapper.setElectrodes(sensor, return_electrode);
    } else {
      Serial.println("ERROR use: electrodes <sensor> <return>");
    }
  } else if (command.startsWith("interval ")) {
    const uint32_t value = command.substring(9).toInt();
    mapper.setInterval(value);
  } else if (command.length() > 0) {
    Serial.println("ERROR unknown command");
  }

  mapper.printStatus();
}

void setup() {
  Serial.begin(115200);
  mapper.begin();
  mapper.printStatus();
  printHelp();
}

void loop() {
  handleSerial();
  mapper.update();
  delay(2);
}
