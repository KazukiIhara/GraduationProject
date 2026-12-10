#include "TitleScene.h"

using namespace LGF;

TitleScene::TitleScene(const InitData& init)
    : IScene(init), camera_(15.0f), light_({ 0.5f, -1.0f, 0.35f }, Color::White, 1.5f) {
    
    //フォント、オプションの設定
    font2dDrawOptions_.color = LGF::Color::White;
    font2dDrawOptions_.anchor = { 0.5f,0.5f };

    title_ = LGF::Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 84u);
    
    texture_ = Texture("../Assets/Textures/TitleBackScreen.png");
    backScreenSprite_ = LGF::Sprite(texture_);
}


void TitleScene::Update() {

}

void TitleScene::Draw() const {
    backScreenSprite_.Draw();
    if (title_.IsValid()) {
        title_.Draw("熱血! チャーハン王", { 1280.0f * 0.5f,720.0f * 0.25f }, font2dDrawOptions_);
        title_.Draw(" A で始める", {1280.0f * 0.5f,720.0f * 0.75f}, font2dDrawOptions_);
    }
}

