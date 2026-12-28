#pragma once

#include <any>

#include "BaseChartModel.hpp"
#include "RelayValue.hpp"

class RelayChartModel : public BaseChartModel<RelayValue> {
protected:
    virtual const std::any GetValue(const int index) const override { return _data[index]._state; }
};
