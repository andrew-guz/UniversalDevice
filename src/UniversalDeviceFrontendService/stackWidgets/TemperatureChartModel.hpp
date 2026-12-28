#pragma once

#include <any>

#include "BaseChartModel.hpp"
#include "ThermometerValue.hpp"

class TemperatureChartModel : public BaseChartModel<ThermometerValue> {
protected:
    virtual const std::any GetValue(const int index) const override { return _data[index]._value; }
};
