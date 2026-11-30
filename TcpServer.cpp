#include "TcpServer.h"
#include "Logger.h"
#include "TcpConnection.h"

#include <strings.h>

EventLoop* CheckLoopNotNull(EventLoop *loop)
{
    if(loop==nullptr)
    {
        LOG_FATAL("%s:%s:%d mainloop is null! \n",__FILE__,__FUNCTION__,__LINE__);

    }
    return loop;
}

TcpServer::TcpServer(EventLoop *loop,const InetAddress &listenAddr,const std::string &nameArg,Option option)
        :loop_(CheckLoopNotNull(loop))
        ,ipPort_(listenAddr.toIpPort())
        ,name_(nameArg)
        ,acceptor_(new Acceptor(loop,listenAddr,option==kReusePort))
        ,threadPool_(new EventLoopThreadPool(loop,name_))
        ,ConnectionCallback_()
        ,MessageCallback_()
        ,nextConnId_(1)
        ,started_(0)//不初始化就无法 调用tcpserver::start(),进行绑定以及启动线程池
{
    //当有新用户连接时，会执行TcpServer::newConnectino回调
    acceptor_->setNewConnectionCallback(std::bind(&TcpServer::newConnection,this,std::placeholders::_1,std::placeholders::_2));
}

TcpServer::~TcpServer()
{
    for(auto &item:connections_)
    {
        TcpConnectionPtr conn(item.second);
        item.second.reset();
        conn->getloop()->runInLoop(std::bind(&TcpConnection::connectDestroyed,conn));
    }
}

 //开启服务器监听
void TcpServer::start()
{
    if(started_++==0)
    {
        threadPool_->start(ThreadInitCallback_);
        loop_->runInLoop(std::bind(&Acceptor::listen,acceptor_.get()));
    }
}

      //设置底层subloop的个数
void TcpServer::setThreadNum(int numThreads)
{
    threadPool_->setThreadNum(numThreads);
}

void TcpServer::newConnection(int sockfd,const InetAddress &peerAddr)
{
    EventLoop *ioloop=threadPool_->getNextLoop();
    char buf[64]={0};
    snprintf(buf,sizeof buf,"-%s#%d",ipPort_.c_str(),nextConnId_);
    ++nextConnId_;
    std::string connName=name_+buf;

    LOG_INFO("TcpServer::newConnection [%s] - new connection [%s] from %s \n",
    name_.c_str(),connName.c_str(),peerAddr.toIpPort().c_str());

    //通过sockfd获取其绑定的人本机的ip地址和端口信息
    sockaddr_in local;
    ::bzero(&local,sizeof local);
    socklen_t addrlen=sizeof local;
    if(::getsockname(sockfd,(sockaddr*)&local,&addrlen)<0)
    {
        LOG_ERROR("sockets::getLocalAddr");
    }
    InetAddress localAddr(local);

    //根据连接成功的sockfd，创建TcpConnection连接对象
    TcpConnectionPtr conn(new TcpConnection(ioloop,connName,sockfd,localAddr,peerAddr));
    connections_[connName]=conn;

    conn->setConnectionCallback(ConnectionCallback_);
    conn->setMessageCallback(MessageCallback_);
    conn->setWriteCompleteCallback(WriteCompleteCallback_);

    //设置如何关闭回调
    conn->setCloseCallback(std::bind(&TcpServer::removeConnection,this,std::placeholders::_1));

    //直接调用TcpConnection::connectEstablished
    ioloop->runInLoop(std::bind(&TcpConnection::connectionEstablished,conn));

}

void TcpServer::removeConnection(const TcpConnectionPtr& conn)
{
    loop_->runInLoop(std::bind(&TcpServer::removeConnectionInLoop,this,conn));
}

void TcpServer::removeConnectionInLoop(const TcpConnectionPtr &conn)
{
    LOG_INFO("TcpServer::removeCOnnectionInloop [%s] -connection %s\n",name_.c_str(),conn->name().c_str());

    connections_.erase(conn->name());
    EventLoop *ioloop=conn->getloop();
    ioloop->queueInLoop(std::bind(&TcpConnection::connectDestroyed,conn));
}