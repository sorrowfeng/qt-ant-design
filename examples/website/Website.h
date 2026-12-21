#pragma once

#include <QString>
#include <functional>

class QWidget;
class AntTable;

QWidget* createControlsPanel(QWidget* parent);
QWidget* createAccountCenter(QWidget* parent);
QWidget* createAccountRight(QWidget* parent);
void createDashboardNavigation(QWidget* parent, QWidget*& sidebar, QWidget*& breadcrumb);
AntTable* createEmployeeTable(QWidget* parent, std::function<void(int, QString)> action);
QWidget* createEmployeePanel(QWidget* parent, AntTable*& table);
QWidget* createDashboard(QWidget* parent);
QWidget* createPreview(bool dashboard, QWidget* parent = nullptr);
QWidget* createWebsite(bool dashboard);
bool saveEmployees(const AntTable& table, const QString& path);
