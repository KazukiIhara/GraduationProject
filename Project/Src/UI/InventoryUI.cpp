#include "InventoryUI.h"
#include "Animals/Inventory/PlayerInventory.h"

void InventoryUI::Initialize() {
	//フォント、オプションの設定
	font2dDrawOptions_.color = LGF::Color::White;
	font2d_ = LGF::Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 48u);
}

void InventoryUI::Update() {
	// - 具材の数を文字列化 -
	// 兎肉の数
	std::string countR = std::format("{}", PlayerInventory::GetInstance()->GetFoodCount("RabbitMeet"));
	// 鹿肉の数
	std::string countD = std::format("{}", PlayerInventory::GetInstance()->GetFoodCount("DeerMeet"));
	// 猪肉の数
	std::string countB = std::format("{}", PlayerInventory::GetInstance()->GetFoodCount("BoarMeet"));

	// 一つにまとめる
	countText_ = "兎 " + countR + "\n鹿 " + countD + "\n猪 " + countB;
}

void InventoryUI::Draw() const {
	if (font2d_.IsValid()) {
		font2d_.Draw(countText_, kBasePosition, font2dDrawOptions_);
	}
}
