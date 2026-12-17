unit MathOps;

interface

uses
  SysUtils;

const
  DefaultValue = 0;

type
  TMode = (ModeA, ModeB);

var
  LastValue: Integer;

function Add(A, B: Integer): Integer;

implementation

function Add(A, B: Integer): Integer;
begin
  Add := A + B;
end;

initialization
  LastValue := DefaultValue;

finalization
  LastValue := 0;

end.
