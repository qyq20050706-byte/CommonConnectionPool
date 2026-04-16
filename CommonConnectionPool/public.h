#pragma once
#include<iostream>
#include<stdio.h>
#include <mysql.h>
#include<string>
#include<queue>
#include<mutex>
#include<atomic>
#include<thread>
#include<memory>
#include<functional>
#include<condition_variable>
#include<ctime>
using namespace std;

#define LOG(str) \
   cout<<__FILE__<<":"<<__LINE__<<" "<<\
   __TIMESTAMP__<<":"<<str<<endl;