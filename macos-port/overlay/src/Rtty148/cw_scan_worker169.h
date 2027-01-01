#ifndef FTFLOW_CW_SCAN_WORKER169_H
#define FTFLOW_CW_SCAN_WORKER169_H
#include "cw_scan169.h"
#include <QThread>
#include <QMutex>
#include <QMutexLocker>
#include <QWaitCondition>
#include <deque>
#include <QElapsedTimer>
class CwScanWorker169 final:public QThread {
 QElapsedTimer lastFeed;QMutex mutex;QWaitCondition wake;std::deque<std::vector<float>>queue;
 std::vector<CwScan169::Label>view;std::vector<CwScan169::Line>textView;std::vector<char>model;
 bool stopping=false,busy=false,overloaded=false,capacity=false,configurePending=true;unsigned epoch=0;
 double clockMs177=0;std::size_t queued=0,activeCount=0,pendingGap=0,dropped=0;CwScan169::Settings173 settings;
 void run()override{CwScan169::Engine engine(model);unsigned local=0;
  for(;;){std::vector<float>block;unsigned version;std::size_t gap=0;bool configure=false;CwScan169::Settings173 parameters;
   {QMutexLocker lock(&mutex);while(queue.empty()&&!stopping)wake.wait(&mutex);if(stopping)return;version=epoch;busy=true;block=std::move(queue.front());queue.pop_front();queued-=block.size();gap=pendingGap;pendingGap=0;configure=configurePending;parameters=settings;configurePending=false;}
   if(local!=version){engine.clear();local=version;configure=true;gap=0;}
   if(configure)engine.configure173(parameters);if(gap)engine.gap173(gap);engine.process(block.data(),block.size());
   {QMutexLocker lock(&mutex);busy=false;if(epoch==version){clockMs177=engine.clockMs177();view=engine.labels();textView=engine.lines();activeCount=engine.active();capacity=engine.atCapacity();}}
  }
 }
public:
 struct Snapshot {
  double receiveMs177=0;std::vector<CwScan169::Line>lines;std::vector<CwScan169::Label>labels;std::size_t active=0;bool overloaded=false,capacity=false;unsigned epoch=0;std::size_t queuedSamples=0,droppedSamples=0;
  Snapshot(std::vector<CwScan169::Label>l,std::size_t a,bool o,bool c,unsigned e,std::vector<CwScan169::Line>t):lines(std::move(t)),labels(std::move(l)),active(a),overloaded(o),capacity(c),epoch(e){}
 };
 explicit CwScanWorker169(std::vector<char>data):model(std::move(data)){
#ifdef Q_OS_MAC
 setStackSize(8*1024*1024);
#endif
 lastFeed.start();start(QThread::LowPriority);}
 ~CwScanWorker169()override{{QMutexLocker lock(&mutex);stopping=true;wake.wakeAll();}wait();}
 void configure173(const CwScan169::Settings173&s){QMutexLocker lock(&mutex);settings=s;configurePending=true;}
 void reset(){QMutexLocker lock(&mutex);++epoch;queue.clear();queued=pendingGap=dropped=0;clockMs177=0;view.clear();textView.clear();activeCount=0;capacity=overloaded=false;configurePending=true;}
 void feed(const float*p,std::size_t n){QMutexLocker lock(&mutex);if(stopping||!p)return;
  if(lastFeed.elapsed()>3000){auto elapsedSamples=std::size_t(std::min<qint64>(60000,lastFeed.elapsed()))*12;if(elapsedSamples>n)pendingGap+=elapsedSamples-n;}lastFeed.restart();
  for(std::size_t at=0;at<n;at+=2048){auto count=std::min(std::size_t(2048),n-at);
   // Discard oldest unprocessed AUDIO at overload, not channel identity/timing.
   // The worker handles one explicit discontinuity retaining learned speeds.
   while(queued+count>48000&&!queue.empty()){auto lost=queue.front().size();queue.pop_front();queued-=lost;pendingGap+=lost;dropped+=lost;overloaded=true;}
   queue.emplace_back(p+at,p+at+count);queued+=count;
  }wake.wakeOne();
 }
 bool drained(){QMutexLocker lock(&mutex);return queue.empty()&&!busy;}
 Snapshot snapshot(){QMutexLocker lock(&mutex);auto lines=textView;const bool stale=lastFeed.elapsed()>3000;if(stale)for(auto&line:lines)line.live=false;Snapshot s(stale?std::vector<CwScan169::Label>():view,stale?0:activeCount,overloaded,capacity,epoch,std::move(lines));s.receiveMs177=clockMs177+(stale?lastFeed.elapsed():0);s.queuedSamples=queued;s.droppedSamples=dropped;return s;}
};
#endif
