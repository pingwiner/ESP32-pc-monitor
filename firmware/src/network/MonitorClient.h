#pragma once

#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

struct MonitorStats {
    float cpuUsage = 0;
    int cpuCores = 0;

    uint64_t memoryTotal = 0;
    uint64_t memoryUsed = 0;
    float memoryPercent = 0;

    uint64_t diskTotal = 0;
    uint64_t diskUsed = 0;
    float diskPercent = 0;

    uint64_t bytesSent = 0;
    uint64_t bytesReceived = 0;
    float rxMbps = 0;
    float txMbps = 0;

    int pFrequencyMHz = 0;
    int eFrequencyMHz = 0;
    int cpuPowerMW = 0;
    int gpuPowerMW = 0;

    String thermalPressure = "Unknown";

    String hostname;
    String ip;
	String date;
	String time;

    // Claude Code status, fed by hooks on the server
    struct Claude {
        String state = "offline";   // offline | idle | busy | attention | done
        String project;
        String tool;
        String detail;
        int sessions = 0;
        int working = 0;
        int since = 0;              // seconds in the current state
    } claude;
};

class MonitorClient {
public:
    bool fetch(MonitorStats& stats) {
        HTTPClient http;

        http.begin("http://192.168.0.105:8080/api/stats");
        http.setTimeout(3000);

        int code = http.GET();

        if (code != HTTP_CODE_OK) {
            http.end();
            return false;
        }

        JsonDocument doc;

        DeserializationError error =
            deserializeJson(doc, http.getStream());

        http.end();

        if (error) {
            return false;
        }

        stats.hostname = doc["hostname"] | "";
        stats.ip = doc["ip"] | "";

        stats.cpuUsage = doc["cpu"]["usage"] | 0.0f;
        stats.cpuCores = doc["cpu"]["cores"] | 0;

        stats.memoryTotal = doc["memory"]["total"] | 0ULL;
        stats.memoryUsed = doc["memory"]["used"] | 0ULL;
        stats.memoryPercent = doc["memory"]["percent"] | 0.0f;

        stats.diskTotal = doc["disk"]["total"] | 0ULL;
        stats.diskUsed = doc["disk"]["used"] | 0ULL;
        stats.diskPercent = doc["disk"]["percent"] | 0.0f;

        stats.bytesSent = doc["network"]["bytes_sent"] | 0ULL;
        stats.bytesReceived = doc["network"]["bytes_recv"] | 0ULL;
        stats.rxMbps = doc["network"]["rx_mbps"] | 0.0f;
        stats.txMbps = doc["network"]["tx_mbps"] | 0.0f;

        stats.pFrequencyMHz =
            doc["processor"]["p_frequency_mhz"] | 0;
        stats.eFrequencyMHz =
            doc["processor"]["e_frequency_mhz"] | 0;
        stats.cpuPowerMW =
            doc["processor"]["cpu_power_mw"] | 0;
        stats.gpuPowerMW =
            doc["processor"]["gpu_power_mw"] | 0;

        stats.thermalPressure =
            doc["thermal"]["pressure"] | "Unknown";

		stats.date = doc["date"].as<String>();
		stats.time = doc["time"].as<String>();

        JsonObject claude = doc["claude"];
        stats.claude.state    = claude["state"] | "offline";
        stats.claude.project  = claude["project"] | "";
        stats.claude.tool     = claude["tool"] | "";
        stats.claude.detail   = claude["detail"] | "";
        stats.claude.sessions = claude["sessions"] | 0;
        stats.claude.working  = claude["working"] | 0;
        stats.claude.since    = claude["since"] | 0;

        return true;
    }
};
