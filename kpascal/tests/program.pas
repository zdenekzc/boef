program MiniDemo;

uses
  SysUtils, OtherUnit in 'other.pas';

const
  Answer = 42;
  Typed: Integer = 7;

type
  TColor = (Red, Green, Blue);
  TCounter = class
  private
    FValue: Integer;
  public
    procedure SetValue(AValue: Integer);
    function GetValue: Integer;
  end;
  TDerivedCounter = class(TCounter)
  public
    function GetDouble: Integer;
  end;

var
  X, Y: Integer;
  Text: string;

procedure TCounter.SetValue(AValue: Integer);
begin
  FValue := AValue;
end;

function TCounter.GetValue: Integer;
begin
  GetValue := FValue;
end;

function TDerivedCounter.GetDouble: Integer;
begin
  GetDouble := FValue * 2;
end;

function Add(A, B: Integer): Integer;
var
  ResultValue: Integer;
begin
  ResultValue := A + B;
  Add := ResultValue;
end;

begin
  X := 1;
  Y := Add(X, Answer);
  if Y > 10 then
    Text := 'large'
  else
    Text := 'small';
  while X < 3 do
    X := X + 1;
  for X := 0 to 2 do
    WriteLn(X);
end.
