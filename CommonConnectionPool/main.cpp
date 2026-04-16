#include"public.h"
#include "Connection.h"
#include "CommonConnectionPool.h"
using namespace std;

int main()
{   //MySQL连接和插入测试
	/*
	Connection conn;

	if (!conn.connect("localhost", 3306, "root", "qyq20050706", "chat")) {
		cout << "数据库连接失败！原因：" <<endl;
		return -1;
	}

	char sql[1024] = { 0 };
	sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
		"zhang san",20,"male");

	if (conn.update(sql)) {
		cout << "数据插入成功！" << endl;
	}
	else {
		cout << "数据插入失败！" << endl;
	}
	*/
	clock_t begin = clock();
	
	
	thread t1([]() {
		ConnectionPool* cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 250; ++i)
		{  //未用连接池

			Connection conn;
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			conn.connect("localhost", 3306, "root", "qyq20050706", "chat");
			conn.update(sql);

			
			/*char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);*/
			
		}
		});
	thread t2([]() {
		ConnectionPool* cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 250; ++i)
		{  //未用连接池

			Connection conn;
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			conn.connect("localhost", 3306, "root", "qyq20050706", "chat");
			conn.update(sql);
			


			/*char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);*/
			
		}
		});
	thread t3([]() {
		ConnectionPool* cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 250; ++i)
		{  //未用连接池

			Connection conn;
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			conn.connect("localhost", 3306, "root", "qyq20050706", "chat");
			conn.update(sql);
			

			/*char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);*/
			
		}
		});

	thread t4([]() {
		ConnectionPool* cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 250; ++i)
		{  //未用连接池
			Connection conn;
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			conn.connect("localhost", 3306, "root", "qyq20050706", "chat");
			conn.update(sql);
			


			/*char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);*/
		}
		});

	t1.join();
	t2.join();
	t3.join();
	t4.join();
	//2796ms （1k条数据 连接池 4线程） 7921ms  （1k条数据 未使用连接池 4线程）
	//9755ms （5k条数据 连接池 4线程） 31120ms  （5k条数据 未使用连接池 4线程）
	//20619ms （10k条数据 连接池 4线程）  57783ms （10k条数据 未使用连接池 4线程）

	clock_t end = clock();
	cout << (end - begin) << "ms" << endl;

#if 0
	for (int i = 0; i < 10000; ++i)
	{  //未用连接池

		/*Connection conn;
		char sql[1024] = { 0 };
		sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
			"zhang san", 20, "male");
		conn.connect("localhost", 3306, "root", "qyq20050706", "chat");
		conn.update(sql);*/
		//运行时间14159ms（1k条数据 未使用连接池 单线程）
		//运行时间61744ms（5k条数据 未使用连接池 单线程）
	   //运行时间164806ms（10k条数据 未使用连接池 单线程）

		shared_ptr<Connection> sp = cp->getConnection();
		char sql[1024] = { 0 };
		sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
			"zhang san", 20, "male");
		sp->update(sql);
		//6713ms （1k条数据 连接池 单线程）
		//27119ms （5k条数据 连接池 单线程）
		//54539ms （10k条数据 连接池 单线程）
	}
#endif
	return 0;
}