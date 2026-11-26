#include "ALF-EWG.hpp"
#include <cstring>

using namespace DisasterCore;
using namespace DisasterCore::Sensors;
using namespace DisasterCore::Alerts;

static AlertLevel classifyHazard(double hazard) {
    if (hazard >= 75.0) return AlertLevel::CRITICAL;
    if (hazard >= 55.0) return AlertLevel::WARNING;
    if (hazard >= 30.0) return AlertLevel::WATCH;
    return AlertLevel::NORMAL;
}

int main() {
    try {
        const GeoCoordinate original = {30.3165, 78.0322};
        GeoCoordinate adjusted = original;
        transformCoordinate(adjusted, 0.002, -0.001);

        TelemetrySample sampleA = {42.0, 38.0, 78.0, 12.0, 3.4};
        TelemetrySample sampleB = {18.0, 25.0, 48.0, 4.0, 2.1};

        SensorStation stationA(101, "Upper Valley", adjusted);
        SensorStation stationB(102, "River Bend", original);
        stationA.update(sampleA);
        stationB.update(sampleB);

        std::cout << "=== ALF-EWG SENSOR GRID SIMULATION ===\n";
        std::cout << stationA << '\n' << stationB << '\n';
        TelemetryAuditor::inspect(stationA, std::cout);

        // Dynamic memory buffer: demonstrate deep copy independence.
        TelemetryBuffer buffer(2);
        buffer.add(sampleA.rainfallMmPerHour);
        buffer.add(sampleA.vibrationHz);
        TelemetryBuffer copiedBuffer(buffer);
        copiedBuffer.add(sampleA.riverLevelMetres);
        std::cout << "Original buffer size=" << buffer.size()
                  << ", copied buffer size=" << copiedBuffer.size() << '\n';

        // Operator + aggregates regional clusters; > prioritizes hazards.
        SensorCluster north;
        north.stationIds.push_back(stationA.id());
        SensorCluster south;
        south.stationIds.push_back(stationB.id());
        SensorCluster region = north + south;
        std::cout << "Regional cluster station count: "
                  << region.stationIds.size() << '\n';

        HazardRecord riskA = {stationA.id(), stationA.hazard()};
        HazardRecord riskB = {stationB.id(), stationB.hazard()};
        std::cout << "Station " << (riskA > riskB ? riskA.stationId : riskB.stationId)
                  << " has the higher hazard index.\n";

        // Unit III: virtual diamond + abstract base pointer runtime dispatch.
        AutonomousHybridProbe probeA(201, sampleA);
        AutonomousHybridProbe probeB(202, sampleB);
        std::vector<BaseSensorNode*> nodes;
        nodes.push_back(&probeA);
        nodes.push_back(&probeB);

        std::cout << "\n--- CYCLICAL SENSOR SWEEP (runtime dispatch) ---\n";
        std::for_each(nodes.begin(), nodes.end(), [](BaseSensorNode* node) {
            TelemetrySample reading = node->readTelemetry();
            std::cout << "Node " << node->deviceId()
                      << " | rainfall=" << reading.rainfallMmPerHour
                      << " mm/h | threshold="
                      << (node->evaluateThreshold() ? "EXCEEDED" : "normal")
                      << '\n';
        });

        EarlyWarningSiren sirenA(1, "Upper Valley");
        EarlyWarningSiren sirenB(2, "River Bend");

        std::vector<SensorStation> stations;
        stations.push_back(stationA);
        stations.push_back(stationB);
        std::sort(stations.begin(), stations.end(),
                  [](const SensorStation& left, const SensorStation& right) {
                      return left.hazard() > right.hazard();
                  });

        std::cout << alertTable;
        Persistence::IncidentLogger logger("data/incidents.dat");

        for (std::size_t i = 0; i < stations.size(); ++i) {
            const double hazard = stations[i].hazard();
            const AlertLevel level = classifyHazard(hazard);
            if (stations[i].id() == stationA.id()) sirenA.dispatch(level);
            else sirenB.dispatch(level);

            std::cout << std::left << std::setw(12) << stations[i].id()
                      << std::setw(18) << stations[i].region()
                      << std::setw(12) << std::fixed << std::setprecision(1) << hazard
                      << (level >= AlertLevel::WARNING ? "ALERT" : "MONITOR")
                      << '\n';

            Persistence::IncidentRecord record;
            record.stationId = stations[i].id();
            record.hazard = hazard;
            record.alertLevel = static_cast<std::int32_t>(level);
            std::memset(record.region, 0, sizeof(record.region));
            std::strncpy(record.region, stations[i].region().c_str(),
                         sizeof(record.region) - 1);
            if (!logger.appendTransactional(record))
                throw SensorFailureException();
        }

        // STL map stores regional routing options; custom functor sorts priority.
        std::map<std::string, std::vector<EvacuationRoute> > routes;
        routes["Upper Valley"].push_back({"Community Hall", 12.0, 180});
        routes["Upper Valley"].push_back({"School Ground", 8.0, 90});
        routes["River Bend"].push_back({"Hill Shelter", 15.0, 250});

        std::cout << "\n--- EVACUATION ROUTE PRIORITY ---\n";
        for (std::map<std::string, std::vector<EvacuationRoute> >::iterator it =
                 routes.begin(); it != routes.end(); ++it) {
            std::sort(it->second.begin(), it->second.end(), RoutePriority());
            std::cout << it->first << ":\n";
            for (std::size_t j = 0; j < it->second.size(); ++j) {
                std::cout << "  " << it->second[j].destination
                          << " | " << it->second[j].estimatedMinutes
                          << " min | capacity " << it->second[j].capacity << '\n';
            }
        }

        const std::vector<Persistence::IncidentRecord> history = logger.readAll();
        std::cout << "\nPersisted incident records: " << history.size() << '\n';
        std::cout << "Active sensor stations: " << SensorStation::activeCount() << '\n';
        std::cout << "Global alert level: "
                  << static_cast<int>(EarlyWarningSiren::globalLevel()) << '\n';
    }
    catch (const SensorFailureException& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    catch (const TelemetryChecksumMismatch& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    catch (const ThresholdOverflowException& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    catch (const std::exception& error) {
        std::cerr << "Unexpected error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
