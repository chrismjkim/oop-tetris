#pragma once

class BlockManager;

class Thief
{
private:
	int targetBlockId = 0; // 0이면 진행 중인 절도 예고가 없음
	int targetCellCount = 0; // 예고 당시 대상 블록에 남아 있던 셀 수
	int resolveTurnId = 0; // 절도 여부를 판정할 턴
	int warningId = 0; // 절도 예고마다 증가하는 이벤트 식별자

public:
    bool hasPendingTarget() const { return targetBlockId != 0; }
    int stealTargetBlock(BlockManager& board);
    int tryTargetBlock(float rate, BlockManager& board, bool canStealGiantBlocks = false); // 블럭을 타겟팅하고 타겟 블럭 id 반환
    void setThiefRate(); 
    int targetBlock();     
    int setTargetCellCount();  

};

