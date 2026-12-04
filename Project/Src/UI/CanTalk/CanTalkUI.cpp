#include "CanTalkUI.h"
#include "Judge/JudgeMan.h"

#include <cassert>

using namespace LGF;

void CanTalkUI::Initialize() {
	// フォント2DDrawOptionsの初期化
	font2dDrawOptions_.color = Color::White;
	font2dDrawOptions_.anchor = { 0.5f, 0.5f };
	// フォント2Dの初期化
	font2d_ = Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 50u);

}

void CanTalkUI::Update() {
	assert(judgeMan_ && "JudgeManインスタンスが設定されていません");

	isDisplay_ = judgeMan_->GetIsNearJudgeMan();
}

void CanTalkUI::Draw() const {
	if (isDisplay_) {
		font2d_.Draw(text_, kBasePosition, font2dDrawOptions_);
	}
}


