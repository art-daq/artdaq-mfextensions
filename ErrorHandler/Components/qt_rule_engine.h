#ifndef ARTDAQ_MFEXTENSIONS_ERRORHANDLER_COMPONENTS_QT_RULE_ENGINE_H_
#define ARTDAQ_MFEXTENSIONS_ERRORHANDLER_COMPONENTS_QT_RULE_ENGINE_H_

#include "ErrorHandler/MessageAnalyzer/ma_rule_engine.h"

#include <QtCore/QObject>
#include <QtCore/QVector>
#include <string>

namespace fhicl {
class ParameterSet;
}  // namespace fhicl

namespace novadaq {
namespace errorhandler {

class qt_rule_engine : public QObject
{
	Q_OBJECT

public:
	// c'tor
	explicit qt_rule_engine(fhicl::ParameterSet const &pset, QObject *parent = nullptr);

	// d'tor
	~qt_rule_engine();

	// rule_engine accessor
	size_t cond_size() const { return engine.cond_size(); }
	size_t rule_size() const { return engine.rule_size(); }

	QVector<QString> cond_names() const;
	QVector<QString> rule_names() const;

	bool is_EHS() const { return engine.is_EHS(); }

	// raw configuration
	fhicl::ParameterSet get_configuration() const
	{
		return engine.get_configuration();
	}

	// condition fields
	QString cond_description(QString const &name) const
	{
		return QString(engine.cond_description(name.toUtf8().constData()).c_str());
	}

	QString cond_sources(QString const &name) const
	{
		return QString(engine.cond_sources(name.toUtf8().constData()).c_str());
	}

	QString cond_regex(QString const &name) const
	{
		return QString(engine.cond_regex(name.toUtf8().constData()).c_str());
	}

	int cond_msg_count(QString const &name) const
	{
		return engine.cond_msg_count(name.toUtf8().constData());
	}

	// rule fields
	QString rule_description(QString const &name) const
	{
		return QString(engine.rule_description(name.toUtf8().constData()).c_str());
	}

	QString rule_expr(QString const &name) const
	{
		return QString(engine.rule_expr(name.toUtf8().constData()).c_str());
	}

	int rule_alarm_count(QString const &name) const
	{
		return engine.rule_alarm_count(name.toUtf8().constData());
	}

	// name list of conditions associated with a rule
	QVector<QString> rule_cond_names(QString const &name) const;

	// enable/disable the rule with given name
	void enable_rule(QString const &name, bool flag)
	{
		engine.enable_rule(name.toUtf8().constData(), flag);
	}

	// enable/disable action
	void enable_EHS(bool flag)
	{
		engine.enable_EHS(flag);
	}

	// reset named rule
	void reset_rule(QString const &name)
	{
		engine.reset_rule(name.toUtf8().constData());
	}

	// reset all rules
	void reset_rules()
	{
		engine.reset_rules();
	}

	// reset named cond
	void reset_cond(QString const &name)
	{
		engine.reset_cond(name.toUtf8().constData());
	}

	// reset all conds
	void reset_conds()
	{
		engine.reset_conds();
	}

	// reset everything
	void reset()
	{
		engine.reset();
	}

	// participants
	void add_participant_group(std::string const &group)
	{
		engine.add_participant_group(group);
	}

	void add_participant_group(std::string const &group, size_t size)
	{
		engine.add_participant_group(group, size);
	}

	void add_participant(std::string const &group, std::string const &app)
	{
		engine.add_participant(group, app);
	}

	void add_participant(std::string const &app)
	{
		engine.add_participant(app);
	}

	size_t get_group_participant_count(std::string const &group) const
	{
		return engine.get_group_participant_count(group);
	}

	size_t get_participant_count() const
	{
		return engine.get_participant_count();
	}

public slots:  // NOLINT

	// receiving a new message
	void feed(qt_mf_msg const &msg) { engine.feed(msg); }

signals:

	// emits when alarms triggered
	void alarm(QString const &  // rule name
	           ,
	           QString const & /*message body*/);

	void match(QString const &);

private:
	void new_alarm(std::string const &rule_name, std::string const &msg);
	void cond_match(std::string const &cond_name);

	ma_rule_engine engine;
};

}  // namespace errorhandler
}  // namespace novadaq

#endif  // ARTDAQ_MFEXTENSIONS_ERRORHANDLER_COMPONENTS_QT_RULE_ENGINE_H_
