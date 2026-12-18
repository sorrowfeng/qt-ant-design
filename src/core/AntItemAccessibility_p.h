#pragma once

class QWidget;

namespace AntItemAccessibility
{
void install();
void reset(QWidget* widget);
void focusChanged(QWidget* widget);
void selectionChanged(QWidget* widget);
}
