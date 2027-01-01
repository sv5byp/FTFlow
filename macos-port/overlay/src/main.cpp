#include "ftflow_paths.h"
#include "HvDecodeList/hvcty.h"
/* MSHV Main
 * Copyright 2015 Hrisimir Hristov, LZ2HV
 * May be used under the terms of the GNU General Public License (GPL)
 */

/*
#include <iostream>
#include <exception>
#include <stdexcept>
#include <string>
*/
 
#include <QApplication>
#include <QScreen>
#include <QSplashScreen>
#include "main_ms.h"
#include "config.h"
#include "ftflow_updates138.h"
#include "Install236/diagnostics236.h"
#include "single_instance148.h"
#include "Upgrade172/install172.h"
//#include <unistd.h> //usleep

//#define TXT_CODEC_LIN "UTF-8"
//#define TXT_CODEC_LIN "Windows-1251"

//#include <QtGui>
/* no used just test
namespace
{
class ExceptionCatchingApplication final
            : public QApplication
{
public:
    explicit ExceptionCatchingApplication (int& argc, char * * argv)
            : QApplication {argc, argv}
    {
    }
    bool notify (QObject * receiver, QEvent * e) override
    {
        try
        {
            return QApplication::notify (receiver, e);
        }
        catch (std::exception const& e)
    {
        QMessageBox::critical(nullptr, "MSHV Fatal error", e.what ());
            throw;
        }
        catch (...)
    {
        QMessageBox::critical(nullptr, "MSHV Unexpected fatal error","...");
            throw;
        }
    }
};
}
*/ 
QSplashScreen *splash = 0;
int main(int argc, char ** argv)
{
    //QApplication::setDesktopSettingsAware(false); remove desktop settings
    QCoreApplication::setAttribute(Qt::AA_DisableWindowContextHelpButton);
    QApplication app(argc,argv);
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC)
    const int previewClose=qEnvironmentVariableIntValue("FTFLOW_MAC_TEST_AUTOCLOSE_MS");
    if(previewClose>=1000&&previewClose<=30000)QTimer::singleShot(previewClose,&app,&QCoreApplication::quit);
#endif
    // Diagnostics must run BEFORE recovery, instance locks, companion repair or radio construction.
    if(app.arguments().contains("--installation-check")){FtChecks236::Dialog checks(QCoreApplication::applicationDirPath());checks.show();return app.exec();}
    const int recovery=FtFlowUpdates138::recoverBeforeRadio();
    if(recovery!=0)return recovery>0?0:1;
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC)
    QString dataError;
    if(!FtFlowPaths::initialize(dataError)){QMessageBox::critical(nullptr,"FTFlow",dataError);return 1;}
    QLockFile profileLock(FtFlowPaths::dataRoot()+"/.running.lock");
    if(!profileLock.tryLock(0)){QMessageBox::information(nullptr,"FTFlow","FTFlow is already running with this user profile.");return 0;}
    if(!QDir::setCurrent(FtFlowPaths::dataRoot()))return 1;
#endif
    _ReadSSAndSet_();
    FtflowSingleInstance148 singleInstance;
    if(!singleInstance.enter())return 0;
    #ifdef Q_OS_WIN
    QString upgradeError;
    if(!FtUpgrade172::ensure(QCoreApplication::applicationDirPath(),upgradeError)){
        QMessageBox::critical(nullptr,"FTFlow update",QStringLiteral("The full update could not be completed. Your settings and contacts are unchanged. Close other FTFlow tools and restart to retry. Keep update-backups if assistance is needed.\n\n")+upgradeError);return 1;
    }
    #endif // Windows companion transaction is not a Linux installation.
    /* no used just test
    ExceptionCatchingApplication app(argc, argv);
    try
    {
    */
    // for RUS ver
    /*QTextCodec::setCodecForLocale (QTextCodec::codecForName (TXT_CODEC_LIN)) ;// UTF-8 hv zaradi imena na failove na BG
    QTextCodec::setCodecForCStrings (QTextCodec::codecForName(TXT_CODEC_LIN));    
    QTextCodec::setCodecForTr(QTextCodec::codecForName(TXT_CODEC_LIN));*/

    QString inst0 = "";
    if (argc>1)//multi-instance
    {
        QString err = ""; //QString oko = "";
        for (int i = 1; i<argc; ++i)
        {
            QString tst = argv[i]; //qDebug()<<tst;
            if (!tst.startsWith("-")) continue;
            if (tst.startsWith("--inst-name=")) inst0 = tst.mid(12,tst.count()-12);//else if (tst.startsWith("--rig-name=" )) inst0 = tst.mid(11,tst.count()-11);//N1MM Eception           	
            else
            {
                err.append(tst);
                if (i<argc-1) err.append(", ");
            }
        }
        if (!err.isEmpty()) 
        {
        	/*QString ttxt = "Command line error\n\nUnknown option: "+err+"\n";
        	if (!inst0.isEmpty()) ttxt.append("Correct option: --inst-name="+inst0+"\n");
        	ttxt.append("\nValid options is:\n--inst-name=\nExample: MSHV_XXX... --inst-name=VHF");
            QMessageBox::critical(nullptr,(QString)APP_NAME,ttxt);*/                                 
            //if (inst0.isEmpty()) return 0;
            QMessageBox::critical(nullptr,(QString)APP_NAME,"Command line error\nUnknown option: "+err+
                                  "\nValid options is:\n--inst-name=\nExample: MSHV_XXX... --inst-name=VHF");
            //return 0;//-1;
        }
        /*if (fver)
        {
        	QMessageBox::information(nullptr,"Application version",(QString)APP_NAME);
        	return 0;  		
        }*/
        if (!inst0.isEmpty()) inst0 = " "+inst0;
    }
    bool f_once = true;
    int time_ms = 3000;
    splash = new QSplashScreen(QPixmap(":/pic/mshv_splash.png"));
    QLabel *label = new QLabel(app.translate("main","Software version")+" "+(QString)VER_MS+" - "+FTFLOW_VERSION);
    label->setStyleSheet("QLabel {color :rgb(158, 204, 241); font: 10pt;}");
    QVBoxLayout *vl = new QVBoxLayout();
    vl->setContentsMargins (5, 22, 5, 5);
    //vl->setContentsMargins (142, 22, 5, 265);
    vl->addWidget(label);
    vl->setAlignment(label,Qt::AlignHCenter | Qt::AlignTop);
    //vl->setAlignment(label,Qt::AlignTop);
    //label->move(100,100);
    splash->setLayout(vl);

    //QFont font;
    //font.setPointSize(10);
    //splash->setFont( font );
    splash->show();
    app.processEvents();//2.60 for LINUX qt5 > 5.15.x
    //splash->showMessage(QObject::tr("Loading:")+" "+QObject::tr("Interface translation"), Qt::AlignRight | Qt::AlignTop,  Qt::white);
    //splash->showMessage("<h2>"+QObject::tr("version ")+VER_MS+"</h2>", Qt::AlignRight | Qt::AlignTop,  Qt::white);
    //splash->showMessage("\n"+QObject::tr("Software version ")+VER_MS, Qt::AlignHCenter  | Qt::AlignTop,  Qt::white);*/

    //app.processEvents();//This is used to accept a click on the screen so that user can cancel the screen

    QElapsedTimer time5;//2.56 stop QTimer
    time5.start();
    //app.processEvents();

    Main_Ms win(inst0);
    //app.processEvents();

    //QString dot = "";
    while (time5.elapsed()<time_ms)
    {
        usleep(300000);	// 10 times
        if (time5.elapsed()>time_ms/2 && f_once) //if (time5.elapsed()>time_ms/2)
        {
            label->setText(app.translate("main","Starting")+" MSHV");//label->setText(dot+app.translate("main","Starting")+" MSHV"+dot);
            f_once = false;
            app.processEvents(); //dot.append('.');
        }
    }
    win.show();
#ifdef Q_OS_MAC
    const QString capture=qEnvironmentVariable("FTFLOW_MAC_TEST_SCREENSHOT");
    if(qEnvironmentVariableIntValue("FTFLOW_MAC_TEST_AUTOCLOSE_MS")>=5000&&!capture.isEmpty()){
      const QString mode=qEnvironmentVariable("FTFLOW_MAC_TEST_MODE");
      if(mode=="FT8"||mode=="FT4"||mode=="FT2")QTimer::singleShot(1500,&win,[&win,mode]{for(auto action:win.findChildren<QAction*>())if(action->isCheckable()&&action->text()==mode){action->setChecked(true);break;}});
      if(mode=="RTTY")QTimer::singleShot(1500,&win,[&win]{for(auto widget:QApplication::allWidgets())if(auto menu=qobject_cast<QMenu*>(widget))for(auto action:menu->actions())if(action->objectName()=="rttyMode148"){action->trigger();return;}});
      QTimer::singleShot(4500,&win,[&win,capture,mode]{QWidget*view=&win;if(mode=="RTTY"){auto workspace=win.findChild<QWidget*>("rtty148Window");if(workspace&&workspace->isVisible())view=workspace;}view->grab().save(capture,"PNG");QJsonObject report;report["visible"]=view->isVisible();HvCty cty(0);report["countries"]=cty.GetCountries().size();report["us_lookup"]=cty.FindCountry("W1AW",true);report["title"]=view->windowTitle();report["wanted_mode"]=mode;QString selected;for(auto a:win.findChildren<QAction*>())if(a->isChecked()&&(a->text()=="FT8"||a->text()=="FT4"||a->text()=="FT2"))selected=a->text();if(mode=="RTTY"&&view!=&win&&view->windowTitle().startsWith("RTTY"))selected="RTTY";report["selected_mode"]=selected;if(mode=="RTTY"){auto bar=view->findChild<QWidget*>("topBar255");auto columns=view->findChild<QWidget*>("qsoColumns208");report["body_gap"]=bar&&columns?columns->y()-bar->geometry().bottom()-1:-1;auto send=view->findChild<QWidget*>("rttySend148");auto stop=view->findChild<QWidget*>("rttyStop148");report["send_stop_visible"]=send&&stop&&send->isVisible()&&stop->isVisible();}const auto frame=view->frameGeometry();const auto area=view->screen()->availableGeometry();report["frame"]=QString("%1,%2 %3x%4").arg(frame.x()).arg(frame.y()).arg(frame.width()).arg(frame.height());report["screen"]=QString("%1,%2 %3x%4").arg(area.x()).arg(area.y()).arg(area.width()).arg(area.height());report["within_screen"]=area.contains(frame);report["frame_width"]=frame.width();report["frame_height"]=frame.height();report["screen_width"]=area.width();report["screen_height"]=area.height();QFile f(capture+".json");if(f.open(QIODevice::WriteOnly))f.write(QJsonDocument(report).toJson());QTimer::singleShot(300,&win,[]{QCoreApplication::quit();});});
    }
#endif
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC)
    // Layout minimums can grow the window after the constructor centres it.
    // Keep an otherwise off-screen initial window inside the current work area;
    // preserve valid saved placement and leave normal/maximized sizing to the WM.
    const auto fitStartupWindow=[&win]{
        if(win.isMaximized()||win.isFullScreen()||!win.screen())return;
        const QRect area=win.screen()->availableGeometry(),frame=win.frameGeometry();
        const QPoint top(qBound(area.left(),frame.left(),qMax(area.left(),area.right()-frame.width()+1)),
                         qBound(area.top(),frame.top(),qMax(area.top(),area.bottom()-frame.height()+1)));
        if(top!=frame.topLeft())win.move(win.pos()+top-frame.topLeft());
    };
    QTimer::singleShot(0,&win,fitStartupWindow);
    QTimer::singleShot(500,&win,fitStartupWindow);
#endif

    if (win.is_active_astro_w) win.Start_astro_m->setChecked(true);
 
    splash->finish(&win);
    delete splash;
    splash = 0;
  
    app.connect( &app, SIGNAL( lastWindowClosed() ), &app, SLOT( quit() ) );
    //qDebug()<<"ffff"<<argc<<argv[0]<<argv[1];
    //FreeConsole();//for windows detached from console
    return app.exec();
    /* no used just test
    }
    catch (std::exception const& e)
    {
        std::cerr << "Error: " << e.what () << '\n';
    }
    catch (...)
    {
        std::cerr << "Unexpected fatal error\n";
        throw;			
    }
    return -1;
    */
}
