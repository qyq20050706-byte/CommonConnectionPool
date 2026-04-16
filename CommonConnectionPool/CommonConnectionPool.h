#pragma once
#include "public.h"
#include "Connection.h"
using namespace std;

/*
* **************************************************************************************************
                       ***连接池功能点介绍***
 -连接池一般包含了数据库连接所用的ip地址、port端口号、用户名和密码以及其它的性能参数
例如初始连接量，最大连接量，最大空闲时间、连接超时时间等
该项目是基于C++语言实现的连接池，主要也是实现以上几个所有连接池都支持的通用基础功能

  1.初始连接量(initSize):
表示连接池事先会和MVSQL Server创建initSize个数的connection连接
当应用发起MVSQL访问时，不用再创建和MSQL Server新的连接，直接从连接池中获取一个可用的连接就可以
使用完成后，并不去释放connection，而是把当前connection再归还到连接池当中

  2.最大连接量(maxSize):
当并发访问MVSQL Server的请求增多时，初始连接量已经不够使用了
此时会根据新的请求数量去创建更多的连接给应用去使用，但是新创建的连接数量上限是maxSize，不能无限制的创建连接
因为每一个连接都会占用一个socket资源，一般连接池和服务器程序是部署在一台主机上的，
如果连接池占用过多的socket资源，那么服务器就不能接收太多的客户端请求了
当这些连接使用完成后，再次归还到连接池当中来维护。

  3.最大空闲时间(maxldleTime):
当访问MySQL的并发请求多了以后，连接池里面的连接数量会动态增加
上限是maxSize个,当这些连接用完再次归还到连接池当中
如果在指定的maxldleTime里面，这些新增加的连接都没有被再次使用过
那么新增加的这些连接资源就要被回收掉，只需要保持初始连接量initSize个连接就可以了

  4.连接超时时间(connectionTimeout):
当MVSQL的并发请求量过大，连接池中的连接数量已经到达maxSize了，而此时没有空闲的连接可供使用
那么此时应用从连接池获取连接无法成功
它通过阻塞的方式获取连接的时间如果超过connectionTimeout时间
那么获取连接失败，无法访问数据库
************************************************************************************************************
*/

/*
实现连接池功能模块
*/
class ConnectionPool {
public:
	//获取连接池对象实例
	static ConnectionPool* getConnectionPool();
	//给外部提供接口，从连接池中获取一个可用的空闲连接
	shared_ptr<Connection> getConnection();

private:
	ConnectionPool(); //单例1 构造函数私有化

	//从配置文件中加载配置项
	bool loadConfigFile(); 

	//运行在独立的线程中，专门负责生产新连接
	void produceConnectionTask();

	//扫描超过maxIdleTime时间的空闲连接对其进行连接回收
	void scannerConnectionTask();

	string _ip;  //mysql的端口地址
	unsigned short _port;  //mysql的端口号3306
	string _username;  //mysql的登录用户名
	string _password;  //mysql的登录密码
	string _dbname;  //连接的数据库名称
	int _initSize;  //连接池的初始连接量
	int _maxSize;  //连接池的最大连接量
	int _maxIdleTime;  //连接池的最大空闲时间
	int _connectionTimeout;  //连接池获取连接的超时时间

	queue<Connection*> _connectionQue; //存储mysql连接的队列
	mutex _queueMutex;  //维护连接队列的线程安全互斥锁
	atomic_int _connectionCnt; //记录连接所创建的connection连接的总数量
	condition_variable cv;//设置条件变量，用于连接生产线程和连接消费线程的通信
};