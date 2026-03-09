#ifndef WEB_DASHBOARD_H
#define WEB_DASHBOARD_H
#include <Arduino.h>
#include <WebServer.h>
#include "config.h"
#include "Analytics.h"
extern SensorReading_t g_latestReading;
extern AnalyticsResult_t g_latestAnalytics;
class WebDashboard {
public:
    WebDashboard();
    void begin();
    void loop();
private:
    WebServer _server;
    void _handleRoot();
    void _handleApiData();
    void _handleApiAnalytics();
    void _handleApiHeatmap();
    void _handleApiCmd();
    void _handleNotFound();
    String _buildHTML();
};
extern WebDashboard Dashboard;
#endif
