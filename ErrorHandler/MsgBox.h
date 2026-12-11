#ifndef ARTDAQ_MFEXTENSIONS_ERRORHANDLER_MSGBOX_H_
#define ARTDAQ_MFEXTENSIONS_ERRORHANDLER_MSGBOX_H_

#include "ErrorHandler/Components/NodeInfo.h"
#include "ErrorHandler/MessageAnalyzer/ma_utils.h"
#include "ui_MsgBox.h"

#include <list>

namespace novadaq {
namespace errorhandler {

class MsgBox : public QDialog, private Ui::MsgBox
{
	Q_OBJECT

public:
	MsgBox(QString const &title, NodeInfo const &info, QDialog *parent = nullptr);

private slots:
	void refreshMsgs();

private:  // NOLINT
	NodeInfo const &node;
};

}  // end of namespace errorhandler
}  // end of namespace novadaq

#endif  // ARTDAQ_MFEXTENSIONS_ERRORHANDLER_MSGBOX_H_
