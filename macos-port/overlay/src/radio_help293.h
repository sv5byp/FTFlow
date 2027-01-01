#include "ftflow_paths.h"
#ifndef FTFLOW_RADIO_HELP293_H
#define FTFLOW_RADIO_HELP293_H
#include <QDialog>
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QDialogButtonBox>
#include <QSettings>
#include <QCoreApplication>
namespace RadioHelp293 {
inline QString text(bool greek){return QString::fromUtf8(greek?R"HELP293(Radio CW — σύνδεση USB/CAT και χειρισμός CW

Το CAT διαβάζει και αλλάζει τη συχνότητα και το mode. Ο χειρισμός CW είναι διαφορετική λειτουργία: το FTFlow παράγει τελείες και παύλες μέσω γραμμής DTR ή RTS της USB σειριακής θύρας. Στο Radio CW δεν εκπέμπεται τόνος από την κάρτα ήχου. Η κάρτα ήχου εξακολουθεί να χρειάζεται για τη λήψη και την αποκωδικοποίηση.

Προετοιμασία
1. Εγκαταστήστε τον κατάλληλο USB driver του κατασκευαστή και συνδέστε τη θύρα USB-B του ραδίου με USB του υπολογιστή. Ένα καλώδιο USB μπορεί να μεταφέρει CAT, ήχο και χειρισμό CW, εφόσον το συγκεκριμένο ράδιο υποστηρίζει αυτές τις λειτουργίες. Δεν συνδέουμε απευθείας καλώδιο RS-232 στην υποδοχή KEY.
2. Στη Διαχείριση Συσκευών των Windows σημειώστε τις πραγματικές COM. Τα COM5/COM6 παρακάτω είναι μόνο παραδείγματα· οι αριθμοί διαφέρουν σε κάθε υπολογιστή.
3. Στο FTFlow ανοίξτε Options > Radio and Network Configuration. Επιλέξτε το ακριβές μοντέλο και απευθείας σειριακό CAT. Χρησιμοποιήστε την ήδη λειτουργική ταχύτητα baud, ίδια με το ράδιο. Επιβεβαιώστε πρώτα ότι αλλαγή του VFO ενημερώνει τη συχνότητα στο FTFlow. Άλλα προγράμματα δεν πρέπει να κρατούν ανοιχτή την ίδια COM.
4. Η αυτόματη επιλογή CW/ψηφιακού USB υποστηρίζεται στα FT-DX10, FT-710 και IC-7300 με απευθείας σειριακό CAT ή Ham Radio Deluxe. Για HRD ακολουθήστε παρακάτω τις οδηγίες ξεχωριστής θύρας χειρισμού CW. Με OmniRig, άλλη δικτυακή σύνδεση ή άλλο μοντέλο η επιλογή mode παραμένει χειροκίνητη.

Παράδειγμα 1 — Yaesu FT-DX10
• Οι οδηγοί Yaesu/Silicon Labs δημιουργούν Enhanced COM και Standard COM. Enhanced = CAT, Standard = χειρισμός PTT/CW. Παράδειγμα: COM5 Enhanced, COM6 Standard. Μην αντιγράψετε αυτούς τους αριθμούς χωρίς έλεγχο.
• Στις ρυθμίσεις Radio του FTFlow κρατήστε την Enhanced COM για CAT, με μοντέλο FTDX10. Στη δεύτερη σειριακή θύρα επιλέξτε και ανοίξτε τη Standard COM. Κρατήστε την επιλεγμένη γραμμή CW ανενεργή ως Always-on και μην τη χρησιμοποιείτε ταυτόχρονα για PTT ή handshake.
• Στο ράδιο: FUNC > CW SETTING > MODE CW > PC KEYING = DTR. Το RTS είναι εναλλακτική μόνο αν επιλεγεί RTS και στο FTFlow. Αρχικά κρατήστε BK-IN OFF. Για την πρώτη εκπομπή προτιμήστε CW BK-IN TYPE = SEMI.
• Στο παράθυρο CW του FTFlow πατήστε CW setup: Keying port = Second serial port (Radio settings), Keying line = DTR. Αποθηκεύστε με OK. Επιλέξτε Radio CW. Το FTFlow ζητά CW/CW-R μέσω CAT και περιμένει επιβεβαίωση. Κρατά την τελευταία επιβεβαιωμένη πλευρά CW για το συγκεκριμένο μοντέλο.
• Επιλέξτε την USB κάρτα ήχου του ραδίου για λήψη. Βάλτε RX Hz κοντά στο CW PITCH του ραδίου, π.χ. 700 Hz και στα δύο. Τα TX Hz/TX Level αφορούν Audio CW, όχι την ισχύ ή τη συχνότητα εκπομπής του Radio CW.
• Όταν φύγετε από CW για FT8/FT4/FT2, PSK, RTTY ή άλλο mode ήχου, ζητείται DATA-U/DIG-U. Οι ήδη σωστές ρυθμίσεις ήχου FT8 πρέπει να παραμείνουν: πηγή DATA από USB. Δεν χρειάζεται CW AUTO MODE για αυτή τη λειτουργία· την αλλαγή την κάνει το CAT του FTFlow.

Παράδειγμα 2 — Icom IC-7300
• Με τον USB driver Icom εμφανίζεται η σειριακή COM του ραδίου και η USB συσκευή ήχου. Στο FTFlow επιλέξτε IC-7300 και αυτή την COM για απευθείας CAT. Η διεύθυνση CI-V πρέπει να αντιστοιχεί στο ράδιο· εργοστασιακά είναι 94h. Κρατήστε ίδια τα baud στο ράδιο και στο πρόγραμμα. Μην αλλάξετε μια ήδη λειτουργική διαμόρφωση χωρίς λόγο.
• Στο ράδιο: MENU > SET > Connectors > USB Serial Function = CI-V, USB Keying (CW) = DTR. Για αυτό το παράδειγμα USB SEND = OFF και USB Keying (RTTY) = OFF, ώστε το DTR να χρησιμοποιείται μόνο για CW. Το κανονικό PTT των audio modes μπορεί να παραμένει μέσω CAT. Αν υπάρχει ειδική υπάρχουσα εγκατάσταση, ελέγξτε τις αναθέσεις πριν τις αλλάξετε.
• Στο FTFlow, CW > CW setup: Keying port = CAT serial port, Keying line = DTR. Το DTR δεν πρέπει να είναι Always-on, handshake ή ταυτόχρονα γραμμή PTT. Αποθηκεύστε και επιλέξτε Radio CW. Δεν ανοίγουμε δεύτερη φορά την ίδια COM με άλλο πρόγραμμα.
• Κρατήστε αρχικά BREAK-IN OFF. Ορίστε CW pitch και RX Hz στην ίδια τιμή, π.χ. 700 Hz. Αφού ελεγχθεί η απελευθέρωση του χειρισμού με Stop, επιλέξτε BK-IN για semi break-in και δοκιμάστε σύντομη εκπομπή. Για τη λήψη χρησιμοποιήστε την USB συσκευή ήχου του IC-7300.
• Μετάβαση σε mode ήχου ζητά USB-D. Για εκπομπή ήχου από USB κρατήστε DATA MOD = USB και τις ήδη σωστές ρυθμίσεις FT8. Το Radio CW δεν χρειάζεται αλλαγή DATA OFF MOD σε USB για να χειρίσει CW.

Σύντομη δοκιμή
1. Πρώτα χωρίς ενισχυτή, με χαμηλή ισχύ και κατάλληλο φορτίο, κρατήστε break-in OFF. Ανοίξτε CW/Radio CW και επιβεβαιώστε την αλλαγή mode στην οθόνη του ραδίου.
2. Στείλτε μικρό κείμενο και πατήστε Stop. Βεβαιωθείτε ότι ο χειρισμός απελευθερώνεται. Με break-in OFF δεν αναμένεται RF εκπομπή. Έπειτα ενεργοποιήστε semi break-in και κάντε σύντομη δοκιμή με χαμηλή ισχύ.
3. Μετά το Stop μεταβείτε σε PSK ή FT8 και ελέγξτε DATA-U στο Yaesu / USB-D στο Icom. Επιστρέψτε σε CW: με αποθηκευμένο Radio CW πρέπει να επιλεγεί ξανά CW. Η επιλογή Audio CW επιστρέφει επίσης στο ψηφιακό USB μετά από Radio CW.
4. Γυρίστε λίγο το VFO: η ένδειξη συχνότητας του FTFlow πρέπει να ακολουθεί την πραγματική ένδειξη CAT, χωρίς να επαναφέρει την παλιά προεπιλογή.

Αν κάτι δεν λειτουργεί
• Δεν αλλάζει mode: ελέγξτε το ακριβές μοντέλο και την COM/baud του άμεσου CAT, ή τη σύνδεση HRD και το μοντέλο που αναφέρει. Το μήνυμα για μη υποστηριζόμενη σύνδεση δεν είναι βλάβη του πομποδέκτη. Εμφανίζεται μία φορά ανά συνεδρία για την ίδια σύνδεση.
• Αλλάζει mode αλλά δεν εκπέμπει: ελέγξτε PC KEYING/USB Keying, σωστή COM και DTR/RTS, καθώς και break-in. Το Radio CW δεν χρησιμοποιεί συνεχή PTT ούτε TX ήχο για τις τελείες/παύλες.
• Δεν επιβεβαιώνεται mode από CAT: η εκπομπή παραμένει μπλοκαρισμένη. Διορθώστε τη σύνδεση και δοκιμάστε ξανά· μια καθυστερημένη απάντηση CAT δεν ξεκινά μόνη της εκπομπή.
• Το φυσικό κλειδί/paddle χρησιμοποιείται ανάμεσα στα μηνύματα του FTFlow ή μετά το Stop. Δεν υπάρχει αυτόματη ανίχνευση προτεραιότητας paddle.
• Αν χαθεί η συχνότητα CAT, η ένδειξη δεν υποκαθιστά την οθόνη του ραδίου. Η επιλογή μιας προεπιλογής είναι εντολή συντονισμού, όχι απόδειξη ότι το ράδιο έχει ήδη συντονιστεί.

Πηγές: Yaesu FT-DX10 Operation Manual (CW operation, PC KEYING), FT-DX10 CAT Operation Reference (USB COM ports), Icom IC-7300 Full Manual (Connectors / USB SEND / USB Keying). Η αρίθμηση σελίδων και η θέση μενού μπορεί να διαφέρει με την έκδοση εγχειριδίου/firmware.

Ham Radio Deluxe: το HRD παραμένει συνδεδεμένο στο ράδιο. Στο FTFlow επιλέξτε σύνδεση CAT δικτύου HRD και ξεχωριστή ανοικτή σειριακή θύρα με γραμμή DTR/RTS για χειρισμό CW. Το PTT test δεν είναι δοκιμή χειρισμού CW. Απαιτείται πρόσφατη επιβεβαίωση CW από το CAT πριν από εκπομπή. Μετά από επανασύνδεση HRD επιλέξτε ξανά Radio CW ή επαναλάβετε το CW setup. Για λήψη ρυθμίστε σωστά το CW pitch και την έξοδο ήχου του ραδίου.

Αν δεν ανοίγει η θύρα χειρισμού CW, το μήνυμα περιλαμβάνει τον κωδικό σφάλματος των Windows. Άλλη εφαρμογή, π.χ. MMSSTV, μπορεί να δεσμεύει τη θύρα ακόμη και κατά τη λήψη. Κλείστε ή αποσυνδέστε την εφαρμογή από τη συγκεκριμένη θύρα. Στο Interface Control, το Retry opening του Port 2 επαναλαμβάνει μόνο τη σύνδεση, χωρίς PTT. Μετά από επιτυχή σύνδεση, δεύτερο ξεχωριστό πάτημα ξεκινά το PTT Test. Μην επιλέγετε τη θύρα CAT απλώς για να παρακάμψετε τη δεσμευμένη θύρα χειρισμού.
)HELP293":R"HELP293(Radio CW — USB/CAT connection and CW keying

CAT controls and reads the radio frequency and operating mode. CW keying is separate: FTFlow generates dots and dashes on a configured USB serial DTR or RTS line. Radio CW does not transmit a soundcard tone. The radio USB audio input to the computer is still needed for receive decoding.

Before starting
Install the manufacturer's USB driver, then connect the radio's USB-B socket to a computer USB port. Where supported, one USB cable carries CAT, audio and keying. Do not connect a computer RS-232 cable directly to a KEY socket. Identify the actual COM numbers in Windows Device Manager. COM5 and COM6 below are examples only.
In FTFlow Options > Radio and Network Configuration, select the exact radio model and direct serial CAT. Keep a working baud rate that matches the radio. First check that turning the VFO updates FTFlow's frequency. Close any other program holding the same COM port.
Automatic CW/digital USB switching supports FT-DX10, FT-710 and IC-7300 through direct serial CAT or Ham Radio Deluxe. For HRD use the separate keying-port instructions below. With OmniRig, other network connections or other models, select the radio mode manually.

Example 1 — Yaesu FT-DX10
The Yaesu/Silicon Labs driver exposes Enhanced COM for CAT and Standard COM for PTT/CW control. For example, COM5 may be Enhanced and COM6 Standard; check your own Device Manager.
Keep Enhanced COM as the CAT port in FTFlow, with model FTDX10. Select and open Standard COM as the second serial port in Radio settings. The chosen CW line must not be Always-on, used as handshake, or shared with PTT.
On the radio, select FUNC > CW SETTING > MODE CW > PC KEYING = DTR. RTS is an alternative only when RTS is selected at both ends. Initially leave BK-IN OFF. Use CW BK-IN TYPE = SEMI for the first RF test.
In the FTFlow CW window, open CW setup: Keying port = Second serial port (Radio settings); Keying line = DTR. Save with OK and select Radio CW. FTFlow requests CW/CW-R through CAT and waits for confirmation. The last confirmed CW side is remembered for that model.
Use the radio USB audio device for reception. Match FTFlow RX Hz to the radio CW PITCH, for example 700 Hz at both ends. TX Hz and TX Level apply to Audio CW, not Radio CW RF output power or dial frequency.
Leaving CW for FT8/FT4/FT2, PSK, RTTY or another audio mode requests DATA-U/DIG-U. Keep the existing working FT8 USB audio source settings. The radio's CW AUTO MODE feature is not required for this switching: FTFlow sends CAT mode commands.

Example 2 — Icom IC-7300
Install the Icom USB driver and identify its serial COM and USB audio device. Select IC-7300 with that direct CAT COM in FTFlow. The CI-V address must match the radio (factory 94h), as must the baud rate. Preserve an already working CAT configuration.
On the radio, MENU > SET > Connectors: USB Serial Function = CI-V; USB Keying (CW) = DTR. For this example use USB SEND = OFF and USB Keying (RTTY) = OFF, reserving DTR for CW. Normal audio-mode PTT can remain via CAT. Check an existing custom installation before changing assignments.
In FTFlow CW setup, choose Keying port = CAT serial port and Keying line = DTR. Disable Always-on or handshake on that line; do not share it with PTT. Save and select Radio CW. Do not open the same COM in another program.
Initially leave BREAK-IN OFF. Match the received CW pitch and FTFlow RX Hz, for example 700 Hz. After checking that Stop releases keying, select BK-IN for semi break-in and test a short message. Select the IC-7300 USB audio device for reception.
Leaving CW for an audio mode requests USB-D. Keep DATA MOD = USB and the working FT8 audio settings. Radio CW does not require changing DATA OFF MOD to USB to generate CW keying.

Test sequence
1. Start without an amplifier, at low power with a suitable load. Leave break-in OFF. Open CW with Radio CW selected and check the radio mode display.
2. Send a short message and press Stop. Check that keying releases. RF output is not expected with break-in OFF. Then enable semi break-in and make a short low-power RF test.
3. After Stop, select PSK or FT8: expect DATA-U on Yaesu or USB-D on Icom. Return to CW: saved Radio CW should select CW again. Choosing Audio CW also requests digital USB after Radio CW.
4. Turn the VFO slightly: FTFlow's displayed frequency should follow the actual CAT frequency without sending the old preset back.

Troubleshooting
No mode change: check the exact model and the direct CAT COM/baud, or the HRD connection and advertised radio model. The unsupported-connection notice describes the connection, not a radio fault; it appears once per session for the same connection.
Mode changes but no RF: check the keying COM, DTR/RTS assignment, PC KEYING/USB Keying, and break-in. Radio CW does not send continuous PTT or a transmit audio tone.
CAT does not confirm the requested mode: transmission remains blocked. Correct the connection and retry. A late CAT reply does not start transmission automatically.
Use the physical key/paddle between FTFlow messages or after Stop. Automatic paddle priority is not implemented. A preset is a tuning request, not confirmation that the radio has reached that frequency.

References: Yaesu FT-DX10 Operation Manual (CW operation, PC KEYING), FT-DX10 CAT Operation Reference (USB COM ports), Icom IC-7300 Full Manual (Connectors / USB SEND / USB Keying). Page numbers and menu layout may vary with manual or firmware version.

Ham Radio Deluxe: keep HRD connected to the radio. In FTFlow select the HRD network CAT connection, and choose a separate open serial port and DTR/RTS line for CW keying. A PTT test is not a CW keying test. FTFlow reads the HRD mode list and requires a fresh CW readback before sending. If the requested mode is absent or not confirmed, transmission stays blocked. Re-enter Radio CW or retry CW setup after reconnecting HRD. CW pitch and audio-input routing must be set on the radio for reception.

If the CW keying port cannot open, the CW message includes the Windows error. Another application (for example MMSSTV) may own the port even while receiving. Close or disconnect that application from the port. In Interface Control, click Retry opening on Port 2; this reconnects only and does not start a PTT test. A second, separate press starts a PTT test after successful connection. Never change to the CAT port just to bypass a busy keying port.
)HELP293");}
inline bool greek(){QSettings s(FtFlowPaths::dataRoot()+"/settings/ms_start",QSettings::IniFormat);return s.value("def_lang",0).toInt()==16;}
inline void show(QWidget *parent,bool el){auto dialog=new QDialog(parent);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setWindowTitle(el?QString::fromUtf8("Radio CW — σύνδεση και παραδείγματα"):QStringLiteral("Radio CW — connection examples"));auto layout=new QVBoxLayout(dialog);auto view=new QTextBrowser(dialog);view->setObjectName("radioCwHelp293");view->setPlainText(text(el));layout->addWidget(view);auto buttons=new QDialogButtonBox(QDialogButtonBox::Close,dialog);layout->addWidget(buttons);QObject::connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::close);dialog->resize(850,650);dialog->show();}
}
#endif
