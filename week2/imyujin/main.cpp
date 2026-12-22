#include	"widget.h"
#include	"KoreanFont.h"
#include	<QApplication>
int	main(int	argc,	char	*argv[])
{
    QApplication	a(argc,	argv);
    setupKoreanFont();
    Widget	w;
    w.show();
    return	a.exec();
}