#ifndef	WIDGET_H
#define	WIDGET_H
#include	<QWidget>
QT_BEGIN_NAMESPACE
namespace	Ui	{	class	Widget;	}
QT_END_NAMESPACE
class	Widget	:	public	QWidget
{
    Q_OBJECT
public:
    Widget(QWidget	*parent	=	nullptr);
    ~Widget();
private	slots:
    void	onAdd();
    void	onUpdate();
    void	onDelete();
    void	onSearch();
    void	onClearSearch();
    void	onSelectionChanged();
private:
    void	addRow(const	QString	&title,	const	QString	&priority,	bool	done);
    void	setRow(int	row,	const	QString	&title,	const	QString	&priority,	bool	done);
    void	clearInputs();
    void	showMessage(const	QString	&text);
    Ui::Widget	*ui;
};
#endif