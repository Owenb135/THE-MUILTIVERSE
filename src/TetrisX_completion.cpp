#include "TetrisX.h"

/**
 * @brief Traverses the completion routine's FSM (BOOM_1 -> BOOM_2 -> DROP -> IDLE).
 */
void TetrisX::advanceCompletion()
{
	if (complFSM == State::BOOM_1)
	{
		completion_1(bottomRow);
		complFrame = 0;
	}
	else if (complFSM == State::BOOM_2 && complFrame == 22)
	{
		completion_2();
		complFrame = 0;
		actionPerformed = true;
	}
	else if (complFSM == State::DROP && complFrame == 15)
	{
		completion_3();
		complFSM = State::IDLE;
		actionPerformed = true;
		newBlock = true;
	}
}

/**
 * @brief Stage 1 of the completion routine: Determines whether and how many rows have been completed. If applicable, the IDs of the affected block cells
 * are assigned code 8 (💥) so that with the next `drawBoard()` call, the first stage of completion is displayed accordingly. Additionally, the function
 * collects the indices of these block cells in `complVec` and initiates stage 2 of the completion routine for subsequent animation stages.
 * @param bottomRow the bottommost row where the `currBlock` encountered a fixed block from which the number of completed rows (max. 4) is to be checked upwards
 */
void TetrisX::completion_1(uint8_t bottomRow)
{
	complFSM = State::IDLE;															// assumption: No line was completed. Reset complFSM to IDLE.
	newBlock = true;																// assumption: a newBlock phase then begins
	complVec.clear();

	std::array<uint16_t, 12> line;													// buffer for candidate indices per row
	bool isContinous = true;														// continuity detection (line without a gap?)
	uint8_t cnt = 0;

	uint16_t endIdx = bottomRow * Configs::COLS + 13;								// -1 is performed directly on the element -> [--endIdx]
	uint16_t begIdx = (bottomRow - 3) * Configs::COLS;								// max. 4 lines are possible, but we index from the start of the line

	while (endIdx > begIdx)															// a maximum of 4 lines are checked
	{
		isContinous &= board[--endIdx].solid;
		line[cnt] = endIdx;

		if (++cnt == 12)
		{
			if (isContinous)														// if 12 elements of a row are SOLID => row completed
			{
				for (uint8_t i = 0; i < 12; ++i)
				{
					complVec.push_back(line[i]);									// store the indices of every cell in the entire row in complVec
					board[line[i]].id = 8;											// mark the block cells of the entire row with code 8 = 💥
				}
				newBlock = false;													// the next newBlock phase begins only after full completion.
				actionPerformed = true;												// an action requiring a visual update is performed
				complFSM = State::BOOM_2;											// next stage of the completion routine
			}
			cnt = 0; isContinous = true;											// reset the control elements
			if (endIdx > 1)
				endIdx -= 2;														// skip the left margin
		}
	}
}

/**
 * @brief Stage 2 of the completion routine: the IDs of the previously identified block cells are assigned the next emoji (Code 9 = 💢),
 * and the next stage of the routine is scheduled.
 */
void TetrisX::completion_2()
{
	for (uint16_t& idx : complVec)
		board[idx].id = 9;															// set the next VISUALS stage by ID (Code 9 = 💢)

	complFSM = State::DROP;															// next stage of the completion routine
}

/**
 * @brief The final stage of the completion routine: the cells marked as completed (`complVec`) are now replaced by the cells located above them,
 * offset by the determined number of rows. Here, too, the loop is exited early for efficiency reasons as soon as an empty row is encountered after
 * all lines to be deleted have been processed. Additionally, the new (lower) indices are set accordingly, and the original cells are marked as empty.
 * Thus, only the relevant stack above the completed area is correctly shifted downwards.
 */
void TetrisX::completion_3()
{
	uint8_t rows = complVec.size() / (Configs::COLS - 2);							// number of rows to delete, excluding the L/R margins
	uint16_t minIdx = rows * Configs::COLS;											// offset now adjusted to a full row of the board (including margins)

	score += Configs::SCORE_TABLE[rows - 1];										// updating the score
	lines += rows;																	// updating the completed lines

	if (level < Configs::SPEEDS.size() - 1)											// only when game speed is NOT at max
	{
		line_cnt += rows;
		if (line_cnt > 9)															// at at least 10th completed line => level += 1
		{
			++level;
			line_cnt -= 10;															// any extra complete lines are retained
		}
	}

	// The algorithm: final stage of the completion routine
	uint8_t cnt = 0, solids = 0, off = Configs::COLS;
	bool checkOffset = true;

	for (uint16_t i = complVec[0]; i > minIdx; --i)									// i = complVec[0]: lowest & last cell to be deleted
	{
		if (checkOffset)
		{
			while (board[i - off].id == 9)
				off += Configs::COLS;												// skip completed lines (detect the number of rows to offset)

			checkOffset = false;
		}

		uint16_t offIdx = i - off;													// pointing to first uncompleted lines rightmost cell

		board[i] = board[offIdx];													// shift the cell down by "off" rows
		board[i].idx = i;															// update Cell.idx to the new location
		board[offIdx] = { offIdx, 0, false };										// set source cell to empty = {offIdx, 0, false}

		if (board[i].solid) ++solids;												// count the SOLID cells

		if (++cnt == 12)															// line finished?
		{
			if (rows > 0) --rows;													// only after all lines to be deleted have been processed
			else if (solids == 0) break;											// check if a line without blocks was encountered => break

			checkOffset = true;														// set -> the offset must be checked again
			solids = 0; cnt = 0;													// reset counter after every full line
			i -= 2; 																// skip margins
		}
	}
}

