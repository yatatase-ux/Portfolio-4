#pragma once
#pragma once
#include <string>

class SceneManager;
class KeyAction;

class SceneBase
{
protected:
public:
	virtual ~SceneBase() = default;
	virtual void Enter(SceneManager* manager) = 0;
	virtual void Input(SceneManager* manager, KeyAction* key) = 0;
	virtual void Update(SceneManager* manager, float deltaTime) = 0;
	virtual void Draw() = 0;
	virtual void Exit(SceneManager* manager) = 0;
	virtual const std::string GetName() const = 0;
};

#define SCENE_CLASS(className)\
	void Enter(SceneManager*  manager);\
	void Input(SceneManager* manager, KeyAction* key);\
	void Update(SceneManager* manager, float deltaTime);\
	void Draw();\
	void Exit(SceneManager*   manager);\
	const std::string GetName()const { return #className; };

#define SCENE_ENTER(className)\
void className::Enter(SceneManager*  manager)\

#define SCENE_INPUT(className)\
void className::Input(SceneManager* manager, KeyAction* key)

#define SCENE_UPDATE(className)\
void className::Update(SceneManager*  manager, float deltaTime)

#define SCENE_EXIT(className)\
void className::Exit(SceneManager*  manager)

#define SCENE_DRAW(className)\
void className::Draw()