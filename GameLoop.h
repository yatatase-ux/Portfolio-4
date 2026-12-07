#pragma once
#include <memory>

class SceneManager;

class GameLoop
{
	std::unique_ptr<SceneManager> SM;

public:

	GameLoop();
	~GameLoop();

	void Loop();
};

