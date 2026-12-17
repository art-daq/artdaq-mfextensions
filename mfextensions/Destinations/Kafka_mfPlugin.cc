#define TRACE_NAME "Kafka_mfPlugin"
#include "TRACE/trace.h"

#include "cetlib/PluginTypeDeducer.h"
#include "cetlib/compiler_macros.h"
#include "fhiclcpp/ParameterSet.h"
#include "fhiclcpp/types/ConfigurationTable.h"
<<<<<<< HEAD
#include "fhiclcpp/types/Sequence.h"

#include "cetlib/compiler_macros.h"
=======
>>>>>>> develop
#include "messagefacility/MessageLogger/MessageLogger.h"
#include "messagefacility/MessageService/ELdestination.h"
#include "messagefacility/Utilities/ELseverityLevel.h"
#include "messagefacility/Utilities/exception.h"

// C/C++ includes
#include <librdkafka/rdkafkacpp.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <map>
#include <utility>
#include <vector>

namespace mfplugins {
using mf::ErrorObj;
using mf::service::ELdestination;

/// <summary>
/// Message Facility Kafka Streamer Destination
/// Sends messages via Kafka
/// </summary>
class ELKafka : public ELdestination
{
public:
	/**
	 * \brief Configuration Parameters for ELKafka
	 */
	struct Config
	{
		/// ELDestination common config parameters
		fhicl::TableFragment<ELdestination::Config> elDestConfig;
		/// "kafka_key" (Default: "artdaq"): Key for grouping log messages in Kafka
		fhicl::Atom<std::string> kafka_key = fhicl::Atom<std::string>{fhicl::Name{"kafka_key"}, fhicl::Comment{"Key for grouping log messages in Kafka"}, "artdaq"};
		/// "kafka_server" (Default: "localhost:30092"): Address of the Kafka service
		fhicl::Atom<std::string> kafka_server = fhicl::Atom<std::string>{fhicl::Name{"kafka_server"}, fhicl::Comment{"Address of the Kafka service"}, "localhost:30092"};
		/// "kafka_client" (Default: Application name from /proc/<pid>/cmdline): Name of this Kafka client
		fhicl::Atom<std::string> kafka_client = fhicl::Atom<std::string>{fhicl::Name{"kafka_client"}, fhicl::Comment{"Name of this Kafka client"}, ""};
		/// "kafka_topic" (Default: ""): Kafka topic for all messages. If empty, the topic is the message category (id)
		fhicl::Atom<std::string> kafka_topic = fhicl::Atom<std::string>{fhicl::Name{"kafka_topic"}, fhicl::Comment{"Kafka topic for all messages. If empty, the topic is the message category (id)"}, ""};
		/// "kafka_format" (Default: "text"): "text" sends the formatted message; "json" sends one JSON object per message ("v" is the version of the JSON fields)
		fhicl::Atom<std::string> kafka_format = fhicl::Atom<std::string>{fhicl::Name{"kafka_format"}, fhicl::Comment{"\"text\" sends the formatted message; \"json\" sends one JSON object per message"}, "text"};
		/// "kafka_fields" (Default: []): "name=value" strings added to every JSON message, e.g. to identify the DAQ instance
		fhicl::Sequence<std::string> kafka_fields = fhicl::Sequence<std::string>{fhicl::Name{"kafka_fields"}, fhicl::Comment{"\"name=value\" strings added to every JSON message, e.g. to identify the DAQ instance"}, std::vector<std::string>()};
		/// "kafka_max_records_per_10s" (Default: 0): Maximum number of messages sent per 10 seconds (0 is no limit). The next message sent gives the number dropped
		fhicl::Atom<size_t> kafka_max_records_per_10s = fhicl::Atom<size_t>{fhicl::Name{"kafka_max_records_per_10s"}, fhicl::Comment{"Maximum number of messages sent per 10 seconds (0 is no limit). The next message sent gives the number dropped"}, 0};
		/// "kafka_exclude_categories" (Default: []): Messages of these categories are not sent, e.g. example messages that a process prints at startup
		fhicl::Sequence<std::string> kafka_exclude_categories = fhicl::Sequence<std::string>{fhicl::Name{"kafka_exclude_categories"}, fhicl::Comment{"Messages of these categories are not sent"}, std::vector<std::string>()};
	};
	/// Used for ParameterSet validation
	using Parameters = fhicl::WrappedTable<Config>;

	/// <summary>
	/// ELKafka Constructor
	/// </summary>
	/// <param name="pset">ParameterSet used to configure ELKafka</param>
	explicit ELKafka(Parameters const& pset);

	/**
	 * \brief Serialize a MessageFacility message to the output
	 * \param o Stringstream object containing message data
	 * \param e MessageFacility object containing header information
	 */
	void routePayload(const std::ostringstream& o, const ErrorObj& e) override;

	~ELKafka() override;

private:
	std::string makeJSON(const ErrorObj& msg, size_t dropped, size_t repeats) const;
	static std::string escapeJSON(const std::string& str);
	static std::string readProcessName();
	static std::string numberOrNull(const std::string& value);

	// Parameters
	std::unique_ptr<RdKafka::Producer> kafka_producer_;
	std::string kafka_key_;
	std::string kafka_topic_;
	bool json_format_;
	std::vector<std::pair<std::string, std::string>> json_fields_;
	std::string partition_;
	std::string process_name_ = readProcessName();                                                                                 ///< "<executable>" or "<executable>-<port>", used when the application name is not set
	std::string artdaq_application_name_ = getenv("ARTDAQ_APPLICATION_NAME") != nullptr ? getenv("ARTDAQ_APPLICATION_NAME") : "";  ///< set by an artdaq process for its art processes
	std::vector<std::string> exclude_categories_;
	size_t max_records_per_10s_;
	time_t rate_window_start_ = 0;
	size_t rate_window_count_ = 0, rate_window_dropped_ = 0, last_window_dropped_ = 0;

	/// Repeats of one message: the first few in a time window are sent, the rest are counted and
	/// the count is sent as "repeats" with the next one that is sent (JSON format only)
	struct Repeat_t
	{
		time_t window_start = 0;
		size_t sent = 0;        ///< in this window
		size_t suppressed = 0;  ///< since the last one sent
	};
	std::map<std::string, Repeat_t> repeats_;
	static constexpr time_t repeat_window_s_ = 60;
	static constexpr size_t repeat_max_per_window_ = 3;
	static constexpr size_t repeat_max_keys_ = 2000;
};

// END DECLARATION
//======================================================================
// BEGIN IMPLEMENTATION

//======================================================================
// ELKafka c'tor
//======================================================================

ELKafka::ELKafka(Parameters const& pset)
    : ELdestination(pset().elDestConfig())
    , kafka_key_(pset().kafka_key())
    , kafka_topic_(pset().kafka_topic())
    , json_format_(pset().kafka_format() == "json")
    , exclude_categories_(pset().kafka_exclude_categories())
    , max_records_per_10s_(pset().kafka_max_records_per_10s())
{
	if (pset().kafka_format() != "json" && pset().kafka_format() != "text")
	{
		throw std::runtime_error("Illegal kafka_format '" + pset().kafka_format() + "', must be \"text\" or \"json\"");
	}
	for (const auto& field : pset().kafka_fields())
	{
		auto i = field.find('=');
		if (i == std::string::npos || i == 0)
		{
			throw std::runtime_error("Illegal kafka_fields entry '" + field + "', must be \"name=value\"");
		}
		json_fields_.emplace_back(field.substr(0, i), field.substr(i + 1));
	}
	// artdaq processes get their partition number from the environment (see artdaq::Globals::GetPartitionNumber)
	{
		auto part = getenv("ARTDAQ_PARTITION_NUMBER");
		if (part == nullptr)
		{
			part = getenv("ARTDAQ_PARTITION");
		}
		partition_ = part != nullptr ? part : "";
	}

	// get process name from '/proc/pid/cmdline'
	std::stringstream ss;
	ss << "//proc//" << getpid() << "//cmdline";
	std::ifstream procfile{ss.str().c_str()};

	std::string procinfo;

	if (procfile.is_open())
	{
		procfile >> procinfo;
		procfile.close();
	}

	size_t end = procinfo.find('\0');
	size_t start = procinfo.find_last_of('/', end);

	std::string app = procinfo.substr(start + 1, end - start - 1);

	RdKafka::Conf* k_conf = RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL);
	std::string errstr;

	k_conf->set("bootstrap.servers", pset().kafka_server(), errstr);
	if (errstr != "")
	{
		throw std::runtime_error(errstr);
	}

	std::string client_id = pset().kafka_client();
	if (client_id == "")
	{
		client_id = app;
	}

	k_conf->set("client.id", client_id, errstr);
	if (errstr != "")
	{
		throw std::runtime_error(errstr);
	}

	// Create producer instance
	kafka_producer_.reset(RdKafka::Producer::create(k_conf, errstr));

	if (errstr != "")
	{
		throw std::runtime_error(errstr);
	}
}

//======================================================================
// Message router ( overriddes ELdestination::routePayload )
//======================================================================
ELKafka::~ELKafka()
{
	if (kafka_producer_)
	{
		kafka_producer_->flush(2000 /* ms */);
	}
}

std::string ELKafka::escapeJSON(const std::string& str)
{
	std::string out;
	out.reserve(str.size() + 20);
	for (const unsigned char c : str)
	{
		switch (c)
		{
			case '"':
				out += "\\\"";
				break;
			case '\\':
				out += "\\\\";
				break;
			case '\n':
				out += "\\n";
				break;
			case '\t':
				out += "\\t";
				break;
			case '\r':
				out += "\\r";
				break;
			default:
				if (c < 0x20 || c == 0x7f)
				{
					char hex[8];
					snprintf(hex, sizeof(hex), "\\u%04x", c);
					out += hex;
				}
				else
				{
					out += static_cast<char>(c);
				}
		}
	}
	return out;
}

// Returns the executable name from /proc/self/cmdline, with "-<port>" appended
// if the process was started with the argument "-p <port>" (e.g. "xdaq.exe-5019").
std::string ELKafka::readProcessName()
{
	std::ifstream procfile("/proc/self/cmdline", std::ios::binary);
	std::vector<std::string> args;
	std::string arg;
	while (procfile.is_open() && std::getline(procfile, arg, '\0'))
	{
		args.push_back(arg);
	}
	if (args.empty() || args[0].empty())
	{
		return "unknown";
	}
	auto name = args[0].substr(args[0].find_last_of('/') + 1);
	for (size_t i = 1; i + 1 < args.size(); ++i)
	{
		if (args[i] == "-p" && !args[i + 1].empty() &&
		    args[i + 1].find_first_not_of("0123456789") == std::string::npos)
		{
			name += "-" + args[i + 1];
			break;
		}
	}
	return name;
}

// Returns value if it is an integer, else "null", to be written as a JSON number.
std::string ELKafka::numberOrNull(const std::string& value)
{
	const size_t start = !value.empty() && value[0] == '-' ? 1 : 0;
	if (value.size() > start && value.size() < 19 && value.find_first_not_of("0123456789", start) == std::string::npos)
	{
		return value;
	}
	return "null";
}

std::string ELKafka::makeJSON(const ErrorObj& msg, size_t dropped, size_t repeats) const
{
	const auto& xid = msg.xid();
	auto text = msg.fullText();
	const size_t max_size = 8000;
	if (text.size() > max_size)
	{
		text = text.substr(0, max_size) + "...";
	}

	// The application name is not a name if the process set it up with a directory, as ots does (".-<host>-0"),
	// then use the process name. The module is "Early" unless art is running a module, then leave it out.
	// An art process started by an artdaq process (e.g. an EventBuilder) has no application name, or "art";
	// then put the name of that artdaq process in front (e.g. "EvBCrv01-art"), from the environment
	// that artdaq::SharedMemoryEventManager sets for its art processes.
	std::string application = xid.application();
	if (application.empty() || application[0] == '.')
	{
		application = process_name_;
	}
	if (!artdaq_application_name_.empty() && application.find(artdaq_application_name_) == std::string::npos)
	{
		application = artdaq_application_name_ + "-" + application;
	}
	const bool has_module = !xid.module().empty() && xid.module() != "Early";

	std::ostringstream json;
	json << "{\"v\":1,\"time\":" << msg.timestamp().tv_sec
	     << ",\"type\":\"console\"";
	for (const auto& field : json_fields_)
	{
		// the fields that are numbers in the records of ots (see ots::OtsKafkaPublisher) are written as numbers
		if (field.first == "portOffset" || field.first == "partitionOffset")
		{
			json << ",\"" << field.first << "\":" << numberOrNull(field.second);
		}
		else
		{
			json << ",\"" << escapeJSON(field.first) << "\":\"" << escapeJSON(field.second) << "\"";
		}
	}
	// "source" is in the records of all ots topics, for a console record it is the application
	json << ",\"host\":\"" << escapeJSON(xid.hostname()) << "\""
	     << ",\"partition\":" << numberOrNull(partition_)
	     << ",\"source\":\"" << escapeJSON(application) << "\""
	     << ",\"level\":\"" << escapeJSON(xid.severity().getName()) << "\""
	     << ",\"category\":\"" << escapeJSON(xid.id()) << "\""
	     << ",\"application\":\"" << escapeJSON(application) << "\"";
	if (has_module)
	{
		json << ",\"module\":\"" << escapeJSON(xid.module()) << "\"";
	}
	json << ",\"file\":\"" << escapeJSON(msg.filename()) << "\""
	     << ",\"line\":" << msg.lineNumber()
	     << ",\"pid\":" << xid.pid()
	     << ",\"time_us\":" << msg.timestamp().tv_usec
	     << ",\"repeats\":" << repeats
	     << ",\"dropped\":" << dropped
	     << ",\"message\":\"" << escapeJSON(text) << "\"}";
	return json.str();
}

void ELKafka::routePayload(const std::ostringstream& oss, const ErrorObj& msg)
{
	const auto& xid = msg.xid();
	if (std::find(exclude_categories_.begin(), exclude_categories_.end(), xid.id()) != exclude_categories_.end())
	{
		return;
	}
	// get the topic
<<<<<<< HEAD
	auto topic = kafka_topic_.empty() ? xid.id() : kafka_topic_;
=======
	auto const& topic = xid.id();
>>>>>>> develop

	auto key = kafka_key_;

	// Send only the first few repeats of one message per time window, e.g. a warning that a module
	// prints for every event. Messages are the same if they come from the same place in the code
	// (category, file and line), or else have the same text when the numbers are left out.
	size_t repeats = 0;
	if (json_format_)
	{
		std::string repeat_key = xid.id() + "|" + msg.filename() + ":" + std::to_string(msg.lineNumber());
		if (msg.filename().empty())
		{
			auto text = msg.fullText().substr(0, 100);
			for (auto& c : text)
			{
				if (c >= '0' && c <= '9') c = '#';
			}
			repeat_key += "|" + text;
		}

		time_t now = time(nullptr);
		if (repeats_.size() > repeat_max_keys_)
		{
			repeats_.clear();  // bound the memory, the counts of suppressed repeats are lost
		}
		auto& repeat = repeats_[repeat_key];
		if (now - repeat.window_start >= repeat_window_s_)
		{
			repeat.window_start = now;
			repeat.sent = 0;
		}
		if (repeat.sent >= repeat_max_per_window_)
		{
			++repeat.suppressed;
			return;
		}
		++repeat.sent;
		repeats = repeat.suppressed;
		repeat.suppressed = 0;
	}

	// limit the message rate, e.g. during an error storm
	size_t dropped = 0;
	if (max_records_per_10s_ > 0)
	{
		time_t now = time(nullptr);
		if (now - rate_window_start_ >= 10)
		{
			last_window_dropped_ += rate_window_dropped_;
			rate_window_start_ = now;
			rate_window_count_ = 0;
			rate_window_dropped_ = 0;
		}
		if (rate_window_count_ >= max_records_per_10s_)
		{
			++rate_window_dropped_;
			return;
		}
		++rate_window_count_;
		dropped = last_window_dropped_;
		last_window_dropped_ = 0;
	}

	std::string binary = json_format_ ? makeJSON(msg, dropped, repeats) : oss.str();
	uint64_t timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	//      RdKafka::Producer::RK_MSG_COPY to be investigated
	RdKafka::ErrorCode err = kafka_producer_->produce(topic,
	                                                  RdKafka::Topic::PARTITION_UA,
	                                                  RdKafka::Producer::RK_MSG_COPY,
	                                                  const_cast<char*>(binary.c_str()),  // NOLINT
	                                                  binary.size(),
	                                                  key.c_str(),
	                                                  key.size(),
	                                                  static_cast<int64_t>(timestamp_ms),
	                                                  nullptr);
	if (err != RdKafka::ERR_NO_ERROR)
	{
		TLOG(TLVL_ERROR) << "Error sending message to Kafka: " << RdKafka::err2str(err);
	}
	kafka_producer_->poll(0);  // serve delivery reports, non-blocking
}
}  // end namespace mfplugins

//======================================================================
//
// makePlugin function
//
//======================================================================

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
#endif
extern "C" {
auto makePlugin(const std::string& /*unused*/, const fhicl::ParameterSet& pset)
{
	return std::make_unique<mfplugins::ELKafka>(pset);
}
}
#ifdef __clang__
#pragma clang diagnostic pop
#endif

DEFINE_BASIC_PLUGINTYPE_FUNC(mf::service::ELdestination)
