// AbstractGame.cpp: определяет точку входа для приложения.
//

#include "AbstractGame.h"
#include <Engine.hpp>
using namespace std;

int main()
{
	AbstractGame::run();
	return 0;
}

void AbstractGame::run()
{
	Engine::CoreEngine::Get().StartEngine();

}
