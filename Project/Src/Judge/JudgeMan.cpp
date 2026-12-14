#include "JudgeMan.h"

#include "imgui.h"
#include "LGF/Input.h"
#include "LGF/LGFMath.h"
#include "LGF/System.h"

#include "AppMath/AppMath.h"
#include "../Player/Player.h"
#include "ConversationData.h"
#include "Input/XboxController.h"

#include <cassert>
#include <random>

using namespace LGF;

JudgeMan::JudgeMan() {
	position_ = kBasePosition;
	rotation_ = kBaseRotation;
	message_ = std::make_unique<Message>();

	//アニメーション初期化
	modelAnimator_.Play("Idle", opt);

}

bool JudgeMan::Update(const Player* player, const LGF::DebugCamera3D& camera) {
	message_->Update(camera);
	bool receivedDish = false;
	const bool isCookingMode = player->IsCookingMode();
	// 調理場を出入りするA入力で、そのまま会話を始めないようにする
	const bool canTalk = !isCookingMode && !wasCookingMode_ && !player->IsNearChineseRange();
	wasCookingMode_ = isCookingMode;
	const auto rightJoyCon = JoyCon::Right();
	const auto xboxController = XboxController::Get();
	const bool isTalkTriggered = canTalk && (Key::C.Trigger() ||
		(rightJoyCon.has_value() && rightJoyCon->Button(GamepadButtonCode::East).Trigger()) ||
		(xboxController.has_value() && xboxController->Button(GamepadButtonCode::South).Trigger()));

	// 審査員がIdle状態のとき
	if (state_ == JudgeManState::Idle) {
		// プレイヤーの位置を取得
		LGF::Vector3 playerPos = player->GetPosition();

		// プレイヤーと審査員の距離を計算
		float distance = Math::Length(playerPos - position_);

		// プレイヤーが一定距離以内にいる場合
		if (canTalk && distance <= talkDistance_) {
			// 会話可能UIを表示
			isNearJudgeMan_ = true;

			// AボタンまたはCキーで会話開始
			if (isTalkTriggered) {
				// メッセージを表示
				message_->SetIsDisplay(true);
				// アニメーションを切り替える
				modelAnimator_.Play("Conversation", opt);

				// 審査するかしないかの判定
				if (grade_ != CookingParameters::JudgeGrade::None) {
					receivedDish = true;
					// 審査員の状態をJP_Introductionに切り替える
					state_ = JudgeManState::JP_Introduction;

					// 導入会話
					if (ConversationData::introduction.count("introductionA"))
					{
						message_->RegisterConversationData({ ConversationData::introduction.at("introductionA") });
					}
				}
				else {
					// 審査員の状態をTalkingに切り替える
					state_ = JudgeManState::Talking;

					// デフォルト会話
					std::string selectedGroup = "";
					std::vector<std::string> group = { "demoA", "demoB", "demoC" };
					std::random_device seedGenerator;
					std::mt19937 randomEngine(seedGenerator());
					int randomIndex = std::uniform_int_distribution<int>(0, static_cast<int>(group.size()) - 1)(randomEngine);
					selectedGroup = group[randomIndex];
					if (ConversationData::demos.count(selectedGroup))
					{
						message_->RegisterConversationData({ ConversationData::demos.at(selectedGroup) });
					}
				}
			}
		}
		else {
			isNearJudgeMan_ = false;
		}
	}
	// 審査員がTalking状態のとき
	else if (state_ == JudgeManState::Talking) {
		// 会話を進める処理
		if (isTalkTriggered) {
			if (!message_->Next()) {
				// 会話が終了した場合、審査員の状態をIdleに切り替える
				state_ = JudgeManState::Idle;
				// アニメーションを切り替える
				modelAnimator_.Play("Idle", opt);
				// メッセージを非表示にする
				message_->SetIsDisplay(false);
			}
		}
		// 会話中にプレイヤーが離れた場合、審査員の状態をIdleに切り替える
		LGF::Vector3 playerPos = player->GetPosition();
		float distance = Math::Length(playerPos - position_);
		if (distance > talkDistance_) {
			state_ = JudgeManState::Idle;
			modelAnimator_.Play("Idle", opt);
			message_->SetIsDisplay(true);
			// 専用のセリフを表示する
			std::string selectedGroup = "";
			std::vector<std::string> group = { "interruptedA", "interruptedB", "interruptedC" };
			std::random_device seedGenerator;
			std::mt19937 randomEngine(seedGenerator());
			int randomIndex = std::uniform_int_distribution<int>(0, static_cast<int>(group.size()) - 1)(randomEngine);
			selectedGroup = group[randomIndex];
			if (ConversationData::interrupted.count(selectedGroup))
			{
				message_->RegisterConversationData({ ConversationData::interrupted.at(selectedGroup) }, AdvanceType::Time);
			}
		}
	}
	// 審査員がJP_Introduction状態のとき
	else if (state_ == JudgeManState::JP_Introduction) {
		// 会話を進める処理
		if (isTalkTriggered) {
			if (!message_->Next()) {
				// 会話が終了した場合、審査員の状態をJP_Tastingに切り替える
				state_ = JudgeManState::JP_Tasting;
				// 試食用のアニメーションモデルに切り替える
				optTasting.loop = true; // 試食アニメーションはループしない
				modelAnimatorTasting_.Play("Eat", optTasting);	// 試食アニメーションを再生
				// メッセージを非表示にする
				message_->SetIsDisplay(false);
				// 試食タイマーをリセット
				tastingTimer_ = 0.0f;
			}
		}
	}
	// 審査員がJP_Tasting状態のとき
	else if (state_ == JudgeManState::JP_Tasting) {
		// 試食中の処理
		tastingTimer_ += (float)System::DeltaTime();

		// アニメーションを終えたらImpression状態にする
		if (tastingTimer_ > tastingTime_) {
			state_ = JudgeManState::JP_Impression;
			// 感想用のアニメーションモデルに切り替える
			modelAnimator_.Play("Conversation", opt);
			tastingTimer_ = 0.0f; // タイマーをリセット

			// 感想会話をセット
			std::string selectedGroup = "";
			std::vector<std::string> group = { "rateS","rateA", "rateB", "rateC" };
			selectedGroup = group[(int)(grade_)-1];
			if (ConversationData::rating.count(selectedGroup))
			{
				message_->RegisterConversationData({ ConversationData::rating.at(selectedGroup) });
			}
			// メッセージを表示
			message_->SetIsDisplay(true);
		}
	}
	// 審査員がimpression状態のとき
	else if (state_ == JudgeManState::JP_Impression) {
		// 会話を進める処理
		if (isTalkTriggered) {
			if (!message_->Next()) {
				// 会話が終了した場合、審査員の状態をUI表示に切り替える
				state_ = JudgeManState::JP_UIDisplay;
				// アニメーションを切り替える
				modelAnimator_.Play("Idle", opt);
				// メッセージを非表示にする
				message_->SetIsDisplay(false);
			}
		}
	}
	// 審査員がUI表示状態のとき
	else if (state_ == JudgeManState::JP_UIDisplay) {
		
	}



	//アニメーション更新
	modelAnimator_.Update((float)System::DeltaTime());
	modelAnimatorTasting_.Update((float)System::DeltaTime());
	return receivedDish;
}

void JudgeMan::Draw() const {
	// モデル描画
	if (model_.IsValid() && state_ != JudgeManState::JP_Tasting) {
		Matrix4x4 worldMatrix = Math::MakeAffineMatrix(
			{ 1.0f, 1.0f, 1.0f },
			Math::MakeQuaternion(rotation_),
			position_
		);

		ModelDrawOptions options{};
		options.color = Color::White;

		model_.Draw(worldMatrix, modelAnimator_, options);
	}

	// 試食用のモデル描画
	if (modelTasting_.IsValid() && state_ == JudgeManState::JP_Tasting) {
		Matrix4x4 worldMatrix = Math::MakeAffineMatrix(
			{ 1.0f, 1.0f, 1.0f },
			Math::MakeQuaternion(rotation_),
			position_
		);
		ModelDrawOptions options{};
		options.color = Color::White;
		modelTasting_.Draw(worldMatrix, modelAnimatorTasting_, options);
	}

	// メッセージの描画
	message_->Draw();
}

void JudgeMan::DrawImGuiDebug()
{
#ifdef _DEBUG
	ImGui::Begin("JudgeMan");

	ImGui::DragFloat3("Position", &position_.x, 0.01f);
	ImGui::DragFloat3("Rotation", &rotation_.x, 0.01f);

	ImGui::End();
#endif
	message_->DrawImGuiDebug();
}
