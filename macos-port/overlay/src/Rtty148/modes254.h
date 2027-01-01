#pragma once
#include <QApplication>
#include <QToolButton>
#include <QMenu>
#include <QHBoxLayout>
#include <QPointer>
#include <functional>
#include "topbar255.h"
#include "layout_limits265.h"
namespace Modes254 {
inline bool availableMac(const QString&id){
#ifdef Q_OS_MAC
 return id!="jtty"&&id!="js8"&&id!="wspr";
#else
 Q_UNUSED(id);return true;
#endif
}
inline QString text(int item){static const char*words[][4]={{"Modes","Return to FT modes","Select another mode directly. Finish transmission before changing modes.","Finish transmission before changing modes."},{"Режими","Назад към FT режимите","Избор на друг режим. Първо завършете предаването.","Първо завършете предаването."},{"Режимы","Вернуться к FT","Выберите другой режим. Сначала завершите передачу.","Сначала завершите передачу."},{"模式","返回 FT 模式","直接选择模式。切换前请结束发射。","请先结束发射。"},{"模式","返回 FT 模式","直接選擇模式。切換前請結束發射。","請先結束發射。"},{"Modos","Volver a modos FT","Seleccione otro modo. Termine la transmisión antes de cambiar.","Termine primero la transmisión."},{"Modes","Torna als modes FT","Seleccioneu un altre mode. Acabeu la transmissió abans de canviar.","Acabeu primer la transmissió."},{"Modos","Voltar aos modos FT","Escolha outro modo. Termine a transmissão antes de mudar.","Termine primeiro a transmissão."},{"Moduri","Înapoi la modurile FT","Selectați alt mod. Încheiați transmisia înainte de schimbare.","Încheiați mai întâi transmisia."},{"Tilstande","Tilbage til FT","Vælg en anden tilstand. Afslut sendingen før skift.","Afslut først sendingen."},{"Tryby","Powrót do FT","Wybierz inny tryb. Najpierw zakończ nadawanie.","Najpierw zakończ nadawanie."},{"Modes","Retour aux modes FT","Choisissez un autre mode. Terminez la transmission avant de changer.","Terminez d’abord la transmission."},{"Modos","Voltar aos modos FT","Escolha outro modo. Termine a transmissão antes de mudar.","Termine primeiro a transmissão."},{"Moduser","Tilbake til FT","Velg en annen modus. Avslutt sendingen før bytte.","Avslutt først sendingen."},{"Modi","Torna ai modi FT","Selezionare un altro modo. Terminare la trasmissione prima del cambio.","Terminare prima la trasmissione."},{"Režimy","Zpět k režimům FT","Vyberte jiný režim. Nejprve dokončete vysílání.","Nejprve dokončete vysílání."},{"Διαμορφώσεις","Επιστροφή στις διαμορφώσεις FT","Επίλεξε απευθείας άλλη διαμόρφωση. Ολοκλήρωσε πρώτα την εκπομπή.","Ολοκλήρωσε πρώτα την εκπομπή πριν αλλάξεις διαμόρφωση."}};return QString::fromUtf8(words[qBound(0,qApp->property("ftflowUiLanguage251").toInt(),16)][qBound(0,item,3)]);}
inline QToolButton*install(QWidget*owner,const QString&current,std::function<void(QString)>switchMode,std::function<bool()>busy){
 if(!owner||!owner->layout())return nullptr;auto button=new QToolButton(owner);button->setObjectName("modes254");button->setText(text(0));auto font=button->font();font.setBold(true);font.setPointSize(qMax(9,font.pointSize()+1));button->setFont(font);button->setStyleSheet("QToolButton{padding:3px 10px;}");button->setPopupMode(QToolButton::InstantPopup);button->setToolTip(text(2));auto menu=new QMenu(button);button->setMenu(menu);
 const QList<QPair<QString,QString>>items={{"cw","CW"},{"rtty","RTTY"},{"jtty","JTTY"},{"js8","JS8"},{"wspr","WSPR"},{"psk","PSK / QPSK"},{"mfsk","Olivia / Contestia"}};
 for(auto item:items){auto a=menu->addAction(item.second);a->setObjectName("mode254-"+item.first);a->setData(item.first);a->setCheckable(true);a->setChecked(item.first==current);a->setEnabled(availableMac(item.first));if(!availableMac(item.first))a->setToolTip("Not included in this macOS trial: requires an external decoder.");else a->setToolTip(text(2));QObject::connect(a,&QAction::triggered,owner,[=]{if(item.first!=current&&!busy())switchMode(item.first);});}
 menu->addSeparator();auto back=menu->addAction(text(1));back->setObjectName("mode254-ft");back->setData("ft");back->setToolTip(text(1));QObject::connect(back,&QAction::triggered,owner,[=]{if(!busy())switchMode("ft");});
 QObject::connect(menu,&QMenu::aboutToShow,owner,[=]{bool blocked=busy();for(auto a:menu->actions())if(!a->isSeparator())a->setEnabled(!blocked&&availableMac(a->data().toString())&&a->data().toString()!=current);});TopBar255::install(owner,button);Layout257::panel(owner,current);Limits265::install(owner);
 // Text panes receive spare height; their captions must never expand into blank bands.
 for(auto label:owner->findChildren<QLabel*>()){
  auto parent=label->parentWidget();auto layout=parent?parent->layout():nullptr;
  bool textPane=false;if(layout)for(int i=0;i<layout->count();++i)
   if(qobject_cast<QPlainTextEdit*>(layout->itemAt(i)->widget()))textPane=true;
  if(textPane)label->setSizePolicy(label->sizePolicy().horizontalPolicy(),QSizePolicy::Maximum);
 }
 for(auto split:owner->findChildren<QSplitter*>())split->setHandleWidth(4);
 return button;
}
}
