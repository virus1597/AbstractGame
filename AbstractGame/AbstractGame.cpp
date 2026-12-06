// AbstractGame.cpp: определяет точку входа для приложения.
//

#include "AbstractGame.h"
#include "Engine/Engine.h"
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
