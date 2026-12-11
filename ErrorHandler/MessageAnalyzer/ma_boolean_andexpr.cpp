
#include "ErrorHandler/MessageAnalyzer/ma_boolean_andexpr.h"

using namespace novadaq::errorhandler;

void ma_boolean_andexpr::reset()
{
	auto it = conds.begin();
	for (; it != conds.end(); ++it) it->reset();
}

bool ma_boolean_andexpr::evaluate(ma_domain& value, ma_domain& alarm, ma_domain const& domain) const
{
	auto it = conds.begin();

	for (; it != conds.end(); ++it)
		if (it->evaluate(value, alarm, domain) == false) return false;

	return true;
}
