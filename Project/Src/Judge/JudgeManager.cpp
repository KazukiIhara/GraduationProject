#include "JudgeManager.h"
#include "imgui.h"
#include "CookingController/CookingSystem.h"

JudgeManager::JudgeManager() {
	judgeMan_ = std::make_unique<JudgeMan>();
}

void JudgeManager::Update(const Player* player, const LGF::DebugCamera3D& camera, CookingSystem* cookingSystem) {
	// 完成した皿を持っている場合だけ試食へ進める
	const bool hasCompletedDish = cookingSystem && cookingSystem->HasCompletedDish();
	if (hasCompletedDish) {
		judgeMan_->SetEvaluationGrade(cookingSystem->GetCompletedDishEvaluation().grade);
	} else {
		judgeMan_->SetEvaluationGrade(CookingParameters::JudgeGrade::None);
	}

	if (judgeMan_->Update(player, camera) && hasCompletedDish) {
		latestEvaluation_ = cookingSystem->GetCompletedDishEvaluation();
		cookingSystem->HandOverCompletedDish();
	}
}

void JudgeManager::Draw() const {
	// 各インスタンスの描画
	judgeMan_->Draw();
	
}

void JudgeManager::DrawImGuiDebug() {
	// 各インスタンスのデバッグ描画
	judgeMan_->DrawImGuiDebug();

	// マネージャーのデバッグ描画
	ImGui::Begin("JudgeManager");
	const char* gradeStr = "Unknown";
	ImVec4 gradeColor(1, 1, 1, 1);
	switch (latestEvaluation_.grade) {
	case CookingParameters::JudgeGrade::None:
		gradeStr = "None: No Evaluation";
		gradeColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::S_Rank:
		gradeStr = "S: S_Rank (Ultimate)";
		gradeColor = ImVec4(1.0f, 0.84f, 0.0f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::A_Rank:
		gradeStr = "A: A_Rank (Splendid)";
		gradeColor = ImVec4(0.2f, 1.0f, 0.4f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::B_Rank:
		gradeStr = "B: B_Rank (Passing)";
		gradeColor = ImVec4(0.4f, 0.8f, 1.0f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::C_Rank:
		gradeStr = "C: C_Rank (Failed)";
		gradeColor = ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
		break;
	}
	ImGui::TextColored(gradeColor, "Latest Dish Rank: %s", gradeStr);
	ImGui::Text("Total Score: %d / 100", latestEvaluation_.totalScore);
	ImGui::TextWrapped("Comment: %s", latestEvaluation_.comment.c_str());
	ImGui::End();

}
