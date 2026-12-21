#include"memorypool.h"
#include<iostream>
int main()
{
	JsonPool p1;
	p1.reset();
	std::cout << "test1 pass" << '\n';
	JsonPool p2;
	p2.allocate(100);
	p2.reset();
	p2.allocate(100);
	std::cout << "test2 pass" << '\n';
	JsonPool p3;
	p3.allocate(100);
	p3.reset();
	p3.reset();
	std::cout << "test3 pass" << '\n';
}