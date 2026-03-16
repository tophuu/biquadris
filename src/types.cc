export module types;

export enum class Direction { Left, Right, Down };

export enum class Rotation { Clockwise, CounterClockwise };

export enum class BlockType { I, J, L, O, S, Z, T, Star };

export enum class SpecialActionType { Blind, Heavy, Force };

export struct Position {
  int row{};
  int col{};
};
