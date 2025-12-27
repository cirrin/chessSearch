ChessSearch first git push readme

How to use:

have a pgn file in the same directory as the executable.

compile your code, for example with: g++ -std=c++17 -O2 -Wall -Wextra chessSearch.cpp -o chessSearch

run your code as such: .\chessSearch chessgame.pgn "8/pppppp1p/6p1/8/3PPP2/8/PPP3PP/8"

Where chessgame.pgn is your pgn file to search through, and the FEN in quotes is the file pawn structure you want to look for.
