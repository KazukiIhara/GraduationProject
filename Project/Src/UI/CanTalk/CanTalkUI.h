#pragma once
#include "UI/BaseUI.h"

class JudgeMan;


/// <summary>
/// 会話可能UI
/// </summary>
class CanTalkUI : public BaseUI
{
public:
	CanTalkUI() = default;
	~CanTalkUI() = default;

	void Initialize() override;
	void Update() override;
	void Draw() const override;

	void SetJudgeMan(JudgeMan* judgeMan) { judgeMan_ = judgeMan; }

private:

	JudgeMan* judgeMan_ = nullptr;

	bool isDisplay_ = false; // 表示状態

	const std::string_view text_ = "Cキーで会話"; // 表示テキスト
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.5f, 720.0f * 0.5f + 100.0f }; // 基準位置


};

