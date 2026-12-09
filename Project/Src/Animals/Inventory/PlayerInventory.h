#pragma once
#include "GameApp.h"

/// <summary>
/// 材料が入るインベントリ
/// </summary>
class PlayerInventory {
public:

	static PlayerInventory* GetInstance();
	~PlayerInventory();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	void Debug();

	/// <summary>
	/// 拾う
	/// </summary>
	void PickUp(const std::string& dropFoodName);
	/// <summary>
	/// 炒飯に具材を入れる
	/// </summary>
	bool IsAddTheFoodInTheCharHan(const std::string& foodName);

	/// <summary>
	/// getter_拾った具材の数
	/// </summary>
	/// <param name="foodName">知りたい具材数</param>
	/// <returns>現在の拾った具材数</returns>
	const uint16_t GetFoodCount(const std::string& foodName);

private:

	static PlayerInventory* sInstance_;

	struct InventoryFood {
		std::string name;
		bool isUse;
	};

	std::list<InventoryFood> pickUpFoods_;
	bool isHaveFood_ = false;
};
