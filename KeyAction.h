#pragma once
#include "DxLib.h"

// ====================================================================
// キー入力
// ====================================================================
enum {
	SPACE,

	USE_KEY_MAX
};

class KeyAction
{
protected:

	static constexpr int KEYS_PER_ACTION = 2;

	// 操作ごとに、反応するキーを最大2つ並べる(使わない枠は -1)
	int key_type[USE_KEY_MAX][KEYS_PER_ACTION] =
	{
		{-1, -1}
	};


	bool key_sw[USE_KEY_MAX] = { false };

public:

	/// <summary>
	/// 長押し
	/// </summary>
	/// <param name="KeyCode">キー</param>
	/// <returns></returns>
	bool Check(int KeyCode)
	{
		for (int i = 0; i < KEYS_PER_ACTION; i++)
		{
			const int code = key_type[KeyCode][i];
			// -1 は「割り当てなし」なので飛ばす
			if (code != -1 && CheckHitKey(code))
			{
				return true;
			}
		}

		return false;
	}

	/// <summary>
	/// 短押し
	/// </summary>
	/// <param name="KeyCode">キー</param>
	/// <returns></returns>
	bool Push(int KeyCode)
	{
		// どれか1つでも押されているか(左右シフトなどはここでまとめて判定済み)
		if (Check(KeyCode))
		{
			if (key_sw[KeyCode] == false)
			{
				key_sw[KeyCode] = true;
				return true;
			}
		}
		else
		{
			key_sw[KeyCode] = false;
		}


		return false;
	}

};