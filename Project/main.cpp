#include <LGF/LGF.h>

#include "GameApp.h"
#include "Scene/AnimalTestScene.h"
#include "Scene/FeatureShowcaseScene.h"
#include "Scene/GamePlayScene.h"
#include "Scene/TitleScene.h"

using namespace LGF;

void Main() {
	Input::RegisterCommand("Showcase.Open", {
		Key::U,
	});

	GameApp sceneManager;
	sceneManager.Register<AnimalTestScene>(SceneNames::AnimalTest);
	sceneManager.Register<GamePlayScene>(SceneNames::GamePlayScene);
	sceneManager.Register<FeatureShowcaseScene>(SceneNames::FeatureShowcase);
	sceneManager.Register<TitleScene>(SceneNames::TitleScene);
	sceneManager.Change(SceneNames::GamePlayScene);

	bool isGameStart_ = false;

	while (System::Update()) {
		sceneManager.Update();
		sceneManager.Draw();

		const auto rightJoyCon = JoyCon::Right();

		if (!isGameStart_ &&
			((rightJoyCon.has_value() && rightJoyCon->Button(GamepadButtonCode::East).Trigger()) || Key::Space.Trigger())) {
			sceneManager.Change(SceneNames::GamePlayScene);
			isGameStart_ = true;
		}
	}
}
