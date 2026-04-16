#include "CommonConnectionPool.h"
#include "public.h"

//线程安全的懒汉单例函数接口
ConnectionPool* ConnectionPool::getConnectionPool() 
{
	static ConnectionPool pool;  //lock和unlock
	return &pool;
}

bool ConnectionPool::loadConfigFile() {

	FILE* pf = fopen("mysql.ini", "r");
	if (pf == nullptr) {
		LOG("mysql.ini file is not exits!");
		return false;
	}
	while (!feof(pf))
	{
		char line[1024] = { 0 };
		fgets(line, 1024, pf);
		string str = line;
		int idx = str.find('=', 0);
		if (idx == -1) //无效的配置项
		{
			continue;
		}
		int endidx = str.find('\n', idx);
		string key = str.substr(0, idx);
		string value = str.substr(idx + 1, endidx-idx - 1);

		if (key == "ip") {
			_ip = value;
		}
		else if (key == "port")
		{
			_port = atoi(value.c_str());
		}
		else if (key == "username")
		{
			_username = value;
		}

		else if (key == "password") {
			_password = value;
		}

		else if (key == "dbname") {
			_dbname = value;
		}

		else if (key == "initSize") {
			_initSize= atoi(value.c_str());
		}

		else if (key == "maxSize") {
			_maxSize = atoi(value.c_str());
		}

		else if (key == "maxIdleTime") {
			_maxIdleTime = atoi(value.c_str());
		}

		else if (key == "connectionTimeout") {
			_connectionTimeout = atoi(value.c_str());
		}
	}
	return true;
}

//连接池的构造
ConnectionPool::ConnectionPool()
{
	//加载配置项
	if (!loadConfigFile()) {
		return;
	}

	//创建初始数量的连接
	for (int i = 0; i < _initSize; ++i)
	{
		Connection* p = new Connection();
		// 关键：判断连接是否成功
		if (p->connect(_ip, _port, _username, _password, _dbname))
		{
			p->refreshsetAlivetime(); //刷新一下开始空闲的起始时间
			_connectionQue.push(p);  // 只有成功，才放入队列
			_connectionCnt++;        // 只有成功，才计数
		}
		else
		{
			// 连接失败：释放该Connection对象（避免内存泄漏），并输出错误日志
			LOG ("初始连接创建失败！IP:" + _ip);
			// 新增：延迟 1 秒后再重试，减少 CPU 占用
			this_thread::sleep_for(chrono::seconds(1));
			delete p;  // 失败的对象必须delete，否则内存泄漏
		}
	}
	
	//启动一个新的线程，作为连接的生产者
	thread produce(bind(&ConnectionPool::produceConnectionTask, this));
	produce.detach();

	//启动一个新的定时线程，扫描超过maxIdleTime时间的空闲连接对其进行连接回收
	thread scanner(bind(&ConnectionPool::scannerConnectionTask, this));
	scanner.detach();
}

//运行在独立的线程中 专门负责新连接
void ConnectionPool::produceConnectionTask() 
{
	//for (;;)
	//{
	//	unique_lock<mutex> lock(_queueMutex);
	//	while (!_connectionQue.empty())
	//	{
	//		cv.wait(lock); //队列不空，此处生产线程进入等待状态

	//	}
	//	//等待完毕之后 若连接数量没有到达预设最大值 则生产一个新的连接
	//	if (_connectionCnt < _maxSize)
	//	{
	//		Connection* p = new Connection();
	//		
	//		if (p->connect(_ip, _port, _username, _password, _dbname))
	//		{
	//			_connectionQue.push(p);  
	//			_connectionCnt++;        
	//		}
	//		else
	//		{
	//			LOG("初始连接创建失败！IP:" + _ip);
	//			delete p;  
	//		}

	//		//通知消费者线程 可以消费这个连接了
	//		cv.notify_all();
	//	}
	//}

	for (;;) {
		unique_lock<mutex> lock(_queueMutex);
		while (_connectionQue.empty())
		{
			cv.wait_for(lock, chrono::microseconds(_connectionTimeout/2));
			if (!_connectionQue.empty() || _connectionCnt >= _maxSize)
			{
				break;
			}
			
		    Connection* p = new Connection();
						
			if (p->connect(_ip, _port, _username, _password, _dbname))
			{
				p->refreshsetAlivetime(); //刷新一下开始空闲的起始时间
				_connectionQue.push(p);  
				_connectionCnt++;        
			}
			else
			{	
				LOG("初始连接创建失败！IP:" + _ip);
				// 新增：延迟 1 秒后再重试，减少 CPU 占用
				this_thread::sleep_for(chrono::seconds(1));
				delete p;  
				continue;
			}
			cv.notify_all();
			
		}
	}
}

//给外部提供接口 从连接池中获取一个可用的空闲操作
shared_ptr<Connection> ConnectionPool::getConnection()
{
	unique_lock<mutex> lock(_queueMutex);
	while (_connectionQue.empty()) //while循环的作用是 在被通知唤醒之后 发现已经被别的进程抢占的话 就继续循环等待
	{
		if (cv_status::timeout== cv.wait_for(lock, chrono::microseconds(_connectionTimeout)))
		{
			if (_connectionQue.empty())
			{
				LOG("获取空闲时间超时 获取连接失败！");
				return nullptr;
			}
		}
	}
	//若队列里有空闲连接 就消费连接
	/*
	但是 返回的shared_ptr指针的默认析构函数是直接释放（delete） 所以还要重载一下它的析构函数
	目的是为了让用完的连接不被delet而是返回连接池被复用
	*/
	shared_ptr<Connection> sp(_connectionQue.front(),
		[&](Connection* pcon)
		{
			//这里是在服务器应用线程中调用的，所以要考虑队列的线程安全
			unique_lock<mutex> lock(_queueMutex);
			pcon->refreshsetAlivetime(); //刷新一下开始空闲的起始时间
			_connectionQue.push(pcon);
		});
	_connectionQue.pop();
	cv.notify_all();  //消费完连接以后，通知生产者线程检查队列状态
	return sp;
}


void ConnectionPool::scannerConnectionTask() 
{
	for (;;)
	{
		//通过sleep模拟定时效果
		this_thread::sleep_for(chrono::seconds(_maxIdleTime));

		//扫描整个队列，释放多余的连接
		unique_lock<mutex> lock(_queueMutex);
		while (_connectionCnt > _initSize)
		{
			Connection* p = _connectionQue.front();
			if (p->getAlivetime() >= (_maxIdleTime * 1000))
			{
				_connectionQue.pop();
				_connectionCnt--;
				delete p;
			}
			else
			{
				break;  //队头的连接都没有查过_maxIdleTime,其他的连接就不可能超过
			}
		}
	}
}