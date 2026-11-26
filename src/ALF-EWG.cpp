#include "ALF-EWG.hpp"
#include <cstring>
#include <limits>

namespace DisasterCore {
namespace Sensors {

GeoCoordinate& transformCoordinate(GeoCoordinate& coordinate, double latitudeOffset,
                                    double longitudeOffset) {
    coordinate.latitude += latitudeOffset;
    coordinate.longitude += longitudeOffset;
    return coordinate; // return by reference avoids copying
}

TelemetryState& accumulateTelemetry(TelemetryState& state,
                                    const TelemetrySample& sample) {
    state.totalRainfall += sample.rainfallMmPerHour;
    state.totalVibration += sample.vibrationHz;
    ++state.samples;
    return state;
}

TelemetryBuffer::TelemetryBuffer(std::size_t capacity)
    : readings_(new double[capacity ? capacity : 1]),
      size_(0), capacity_(capacity ? capacity : 1) {}

TelemetryBuffer::TelemetryBuffer(const TelemetryBuffer& other)
    : readings_(new double[other.capacity_]),
      size_(other.size_), capacity_(other.capacity_) {
    std::copy(other.readings_, other.readings_ + other.size_, readings_);
}

TelemetryBuffer& TelemetryBuffer::operator=(const TelemetryBuffer& other) {
    if (this != &other) {
        double* replacement = new double[other.capacity_];
        std::copy(other.readings_, other.readings_ + other.size_, replacement);
        delete[] readings_;
        readings_ = replacement;
        size_ = other.size_;
        capacity_ = other.capacity_;
    }
    return *this;
}

TelemetryBuffer::~TelemetryBuffer() { delete[] readings_; }

void TelemetryBuffer::expand() {
    const std::size_t newCapacity = capacity_ * 2;
    double* replacement = new double[newCapacity];
    std::copy(readings_, readings_ + size_, replacement);
    delete[] readings_;
    readings_ = replacement;
    capacity_ = newCapacity;
}

void TelemetryBuffer::add(double value) {
    if (size_ == capacity_) expand();
    readings_[size_++] = value;
}
std::size_t TelemetryBuffer::size() const { return size_; }
double TelemetryBuffer::at(std::size_t index) const {
    if (index >= size_) throw std::out_of_range("TelemetryBuffer index out of range");
    return readings_[index];
}

int SensorStation::activeStations_ = 0;

SensorStation::SensorStation(int id, const std::string& region, const GeoCoordinate& location)
    : stationId_(id), region_(region), location_(location), latest_(),
      hazard_(0.0) {
    ++activeStations_;
}

SensorStation::SensorStation(const SensorStation& other)
    : stationId_(other.stationId_), region_(other.region_), location_(other.location_),
      latest_(other.latest_), hazard_(other.hazard_) {
    ++activeStations_;
}

SensorStation::~SensorStation() { --activeStations_; }
int SensorStation::id() const { return stationId_; }
const std::string& SensorStation::region() const { return region_; }
double SensorStation::hazard() const { return hazard_; }

void SensorStation::update(const TelemetrySample& sample) {
    if (sample.rainfallMmPerHour < 0 || sample.slopeDegrees < 0 ||
        sample.soilSaturation < 0 || sample.vibrationHz < 0 ||
        sample.riverLevelMetres < 0) {
        throw SensorFailureException();
    }
    if (sample.soilSaturation > 100.0) throw ThresholdOverflowException();

    latest_ = sample;
    const double rainfallRisk = computeHazardIndex(static_cast<float>(sample.rainfallMmPerHour),
                                                    sample.slopeDegrees);
    const double soilRisk = computeHazardIndex(sample.soilSaturation,
                                               static_cast<float>(sample.vibrationHz));
    hazard_ = std::max(rainfallRisk, soilRisk);
    if (hazard_ > 100.0) throw ThresholdOverflowException();
}

int SensorStation::activeCount() { return activeStations_; }

std::ostream& operator<<(std::ostream& out, const SensorStation& station) {
    out << "Station " << station.stationId_ << " | Region: " << station.region_
        << " | Coordinates: (" << station.location_.latitude << ", "
        << station.location_.longitude << ") | Hazard: "
        << std::fixed << std::setprecision(1) << station.hazard_;
    return out;
}

std::istream& operator>>(std::istream& in, SensorStation& station) {
    TelemetrySample sample;
    in >> sample.rainfallMmPerHour >> sample.slopeDegrees
       >> sample.soilSaturation >> sample.vibrationHz
       >> sample.riverLevelMetres;
    if (in) station.update(sample);
    return in;
}

void TelemetryAuditor::inspect(const SensorStation& station, std::ostream& out) {
    // Friend class can inspect private raw metrics without public getters.
    out << "[AUDIT] station=" << station.stationId_
        << ", raw soil saturation=" << station.latest_.soilSaturation
        << ", raw vibration=" << station.latest_.vibrationHz
        << ", river level=" << station.latest_.riverLevelMetres << "m\n";
}

SensorCluster SensorCluster::operator+(const SensorCluster& other) const {
    SensorCluster combined = *this;
    combined.stationIds.insert(combined.stationIds.end(),
                               other.stationIds.begin(), other.stationIds.end());
    return combined;
}

bool HazardRecord::operator>(const HazardRecord& other) const {
    return hazard > other.hazard;
}

PowerSubsystem::PowerSubsystem(double percentage)
    : batteryPercentage_(percentage < 0 ? 0 : (percentage > 100 ? 100 : percentage)) {}
bool PowerSubsystem::hasPower() const { return batteryPercentage_ > 5.0; }
double PowerSubsystem::batteryPercentage() const { return batteryPercentage_; }

DisasterTelemetryDevice::DisasterTelemetryDevice(int id) : deviceId_(id) {}
DisasterTelemetryDevice::~DisasterTelemetryDevice() {}
int DisasterTelemetryDevice::deviceId() const { return deviceId_; }

BaseSensorNode::BaseSensorNode(int id, double battery)
    : DisasterTelemetryDevice(id), power_(battery) {}
BaseSensorNode::~BaseSensorNode() {}

SolarPoweredNode::SolarPoweredNode(double chargeRate)
    : DisasterTelemetryDevice(), solarChargeRate_(chargeRate) {}
SolarPoweredNode::~SolarPoweredNode() {}

WirelessLoRaTransceiver::WirelessLoRaTransceiver(int signalStrength)
    : DisasterTelemetryDevice(), signalStrength_(signalStrength) {}
WirelessLoRaTransceiver::~WirelessLoRaTransceiver() {}

AutonomousHybridProbe::AutonomousHybridProbe(int id, const TelemetrySample& sample)
    : DisasterTelemetryDevice(id), BaseSensorNode(id, 92.0),
      SolarPoweredNode(2.5), WirelessLoRaTransceiver(87), sample_(sample) {}

TelemetrySample AutonomousHybridProbe::readTelemetry() { return sample_; }

bool AutonomousHybridProbe::evaluateThreshold() const {
    const double risk = std::max(
        computeHazardIndex(static_cast<float>(sample_.rainfallMmPerHour), sample_.slopeDegrees),
        computeHazardIndex(sample_.soilSaturation, static_cast<float>(sample_.vibrationHz)));
    return risk >= 60.0 && power_.hasPower();
}

} // namespace Sensors

namespace Alerts {

AlertLevel EarlyWarningSiren::globalLevel_ = AlertLevel::NORMAL;

EarlyWarningSiren::EarlyWarningSiren(int id, const std::string& region)
    : sirenId_(id), region_(region), active_(false) {}

void EarlyWarningSiren::dispatch(AlertLevel level) {
    if (static_cast<int>(level) > static_cast<int>(globalLevel_))
        globalLevel_ = level;
    active_ = level >= AlertLevel::WARNING;
    std::cout << "[SIREN " << sirenId_ << "] " << region_ << ": "
              << (active_ ? "ALERT DISPATCHED" : "monitoring") << '\n';
}
bool EarlyWarningSiren::isActive() const { return active_; }
AlertLevel EarlyWarningSiren::globalLevel() { return globalLevel_; }
void EarlyWarningSiren::setGlobalLevel(AlertLevel level) { globalLevel_ = level; }

bool RoutePriority::operator()(const EvacuationRoute& left,
                               const EvacuationRoute& right) const {
    // Higher capacity and shorter travel time receive higher priority.
    const double leftScore = left.capacity / (left.estimatedMinutes + 1.0);
    const double rightScore = right.capacity / (right.estimatedMinutes + 1.0);
    return leftScore > rightScore;
}

std::ostream& alertTable(std::ostream& out) {
    out << "\n========== REGIONAL ALERT DISPATCH ==========\n"
        << std::left << std::setw(12) << "STATION"
        << std::setw(18) << "REGION"
        << std::setw(12) << "RISK"
        << "STATUS\n"
        << "---------------------------------------------\n";
    return out;
}

} // namespace Alerts

namespace Persistence {

IncidentLogger::IncidentLogger(const std::string& filename) : filename_(filename) {}

bool IncidentLogger::appendTransactional(const IncidentRecord& record) {
    std::fstream file(filename_.c_str(),
                      std::ios::in | std::ios::out | std::ios::binary);
    if (!file) {
        std::ofstream create(filename_.c_str(), std::ios::binary);
        create.close();
        file.open(filename_.c_str(),
                  std::ios::in | std::ios::out | std::ios::binary);
    }
    if (!file) return false;

    file.seekp(0, std::ios::end);
    const std::streampos transactionStart = file.tellp();

    file.write(reinterpret_cast<const char*>(&record), sizeof(record));
    if (!file) {
        // Roll back a partial write to the transaction start.
        file.clear();
        file.seekp(transactionStart);
        file.flush();
        file.close();
        std::fstream rollback(filename_.c_str(),
                              std::ios::in | std::ios::out | std::ios::binary);
        rollback.seekp(transactionStart);
        rollback.close();
        return false;
    }
    file.flush();
    const bool success = static_cast<bool>(file);
    if (!success) {
        file.clear();
        file.seekp(transactionStart);
        file.close();
        std::fstream rollback(filename_.c_str(),
                              std::ios::in | std::ios::out | std::ios::binary);
        rollback.seekp(transactionStart);
        rollback.close();
        return false;
    }
    file.close();
    return true;
}

std::vector<IncidentRecord> IncidentLogger::readAll() const {
    std::vector<IncidentRecord> records;
    std::ifstream file(filename_.c_str(), std::ios::binary);
    if (!file) return records;

    IncidentRecord record;
    while (file.read(reinterpret_cast<char*>(&record), sizeof(record))) {
        records.push_back(record);
    }
    if (!file.eof()) throw TelemetryChecksumMismatch();
    return records;
}

} // namespace Persistence

const char* SensorFailureException::what() const noexcept {
    return "Sensor failure: invalid or unavailable telemetry reading.";
}
const char* TelemetryChecksumMismatch::what() const noexcept {
    return "Persistence failure: incident record stream is incomplete or corrupted.";
}
const char* ThresholdOverflowException::what() const noexcept {
    return "Threshold overflow: telemetry value exceeded its permitted range.";
}

} // namespace DisasterCore
