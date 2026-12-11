#include "MVReceiver.hh"
#include "moc_MVReceiver.cpp"  // NOLINT
mfviewer::MVReceiver::MVReceiver(fhicl::ParameterSet const& /*pset*/)
    : stopRequested_(false)
{
	std::cout << "MVReceiver Constructor" << std::endl;  // NOLINT(runtime/output_format)
}
