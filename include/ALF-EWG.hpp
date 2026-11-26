#ifndef ALF_EWG_HPP
#define ALF_EWG_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace DisasterCore {

struct GeoCoordinate {
    double latitude;
    double longitude;
};

struct TelemetrySample {
    double rainfallMmPerHour;
    double slopeDegrees;
    double soilSaturation;
    double vibrationHz;
    double riverLevelMetres;
};

struct TelemetryState {
    double totalRainfall;
    double totalVibration;
    unsigned int samples;
    TelemetryState() : totalRainfall(0.0), totalVibration(0.0), samples(0) {}
};

namespace Sensors {

// Unit I: inline calculations, overloads, reference arguments and return-by-reference.
inline double clampRisk(double value) {
    return value < 0.0 ? 0.0 : (value > 100.0 ? 100.0 : value);
}

inline double computeHazardIndex(float rainfallMmPerHour, double slopeDegrees) {
    return clampRisk((rainfallMmPerHour * 0.65) + (slopeDegrees * 0.75));
}

inline double computeHazardIndex(double soilSaturation, float vibrationHz) {
    return clampRisk((soilSaturation * 0.60) + (vibrationHz * 2.0));
}

GeoCoordinate& transformCoordinate(GeoCoordinate& coordinate, double latitudeOffset,
                                    double longitudeOffset);
TelemetryState& accumulateTelemetry(TelemetryState& state,
                                    const TelemetrySample& sample);

class TelemetryBuffer {
private:
    double* readings_;
    std::size_t size_;
    std::size_t capacity_;
    void expand();

public:
    explicit TelemetryBuffer(std::size_t capacity = 4);
    TelemetryBuffer(const TelemetryBuffer& other);              // deep copy
    TelemetryBuffer& operator=(const TelemetryBuffer& other);   // deep copy assignment
    ~TelemetryBuffer();

    void add(double value);
    std::size_t size() const;
    double at(std::size_t index) const;
};

class TelemetryAuditor;

class SensorStation {
private:
    int stationId_;
    std::string region_;
    GeoCoordinate location_;
    TelemetrySample latest_;
    double hazard_;
    static int activeStations_;

    friend class TelemetryAuditor;

public:
    SensorStation(int id, const std::string& region, const GeoCoordinate& location);
    SensorStation(const SensorStation& other);
    ~SensorStation();

    int id() const;
    const std::string& region() const;
    double hazard() const;
    void update(const TelemetrySample& sample);
    static int activeCount();

    friend std::ostream& operator<<(std::ostream& out, const SensorStation& station);
    friend std::istream& operator>>(std::istream& in, SensorStation& station);
};

class TelemetryAuditor {
public:
    static void inspect(const SensorStation& station, std::ostream& out);
};

struct SensorCluster {
    std::vector<int> stationIds;
    SensorCluster operator+(const SensorCluster& other) const;
};

struct HazardRecord {
    int stationId;
    double hazard;
    bool operator>(const HazardRecord& other) const;
};

class PowerSubsystem {
private:
    double batteryPercentage_;
public:
    explicit PowerSubsystem(double percentage = 100.0);
    bool hasPower() const;
    double batteryPercentage() const;
};

// Root of the virtual-inheritance diamond.
class DisasterTelemetryDevice {
protected:
    int deviceId_;
public:
    explicit DisasterTelemetryDevice(int id = 0);
    virtual ~DisasterTelemetryDevice();
    int deviceId() const;
};

class BaseSensorNode : virtual public DisasterTelemetryDevice {
protected:
    PowerSubsystem power_; // containership: independent component object
public:
    BaseSensorNode(int id, double battery);
    virtual ~BaseSensorNode();
    virtual TelemetrySample readTelemetry() = 0;
    virtual bool evaluateThreshold() const = 0;
};

class SolarPoweredNode : virtual public DisasterTelemetryDevice {
protected:
    double solarChargeRate_;
public:
    explicit SolarPoweredNode(double chargeRate = 1.0);
    virtual ~SolarPoweredNode();
};

class WirelessLoRaTransceiver : virtual public DisasterTelemetryDevice {
protected:
    int signalStrength_;
public:
    explicit WirelessLoRaTransceiver(int signalStrength = 80);
    virtual ~WirelessLoRaTransceiver();
};

class AutonomousHybridProbe : public BaseSensorNode,
                              public SolarPoweredNode,
                              public WirelessLoRaTransceiver {
private:
    TelemetrySample sample_;
public:
    AutonomousHybridProbe(int id, const TelemetrySample& sample);
    TelemetrySample readTelemetry();
    bool evaluateThreshold() const;
};

} // namespace Sensors

namespace Alerts {

enum class AlertLevel { NORMAL = 0, WATCH = 1, WARNING = 2, CRITICAL = 3 };

class EarlyWarningSiren {
private:
    int sirenId_;
    std::string region_;
    bool active_;
    static AlertLevel globalLevel_;
public:
    EarlyWarningSiren(int id, const std::string& region);
    void dispatch(AlertLevel level);
    bool isActive() const;
    static AlertLevel globalLevel();
    static void setGlobalLevel(AlertLevel level);
};

struct EvacuationRoute {
    std::string destination;
    double estimatedMinutes;
    int capacity;
};

struct RoutePriority {
    bool operator()(const EvacuationRoute& left, const EvacuationRoute& right) const;
};

std::ostream& alertTable(std::ostream& out);

} // namespace Alerts

namespace Persistence {

struct IncidentRecord {
    std::int32_t stationId;
    double hazard;
    std::int32_t alertLevel;
    char region[32];
};

class IncidentLogger {
private:
    std::string filename_;
public:
    explicit IncidentLogger(const std::string& filename);
    bool appendTransactional(const IncidentRecord& record);
    std::vector<IncidentRecord> readAll() const;
};

} // namespace Persistence

class SensorFailureException : public std::exception {
public:
    const char* what() const noexcept;
};

class TelemetryChecksumMismatch : public std::exception {
public:
    const char* what() const noexcept;
};

class ThresholdOverflowException : public std::exception {
public:
    const char* what() const noexcept;
};

} // namespace DisasterCore

#endif
