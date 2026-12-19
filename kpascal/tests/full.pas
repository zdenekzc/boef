unit FullPascal;

{ the parts of pas.g that minipas.g did not have }

interface

uses SysUtils;

type
  TPoint = record
    X, Y: Integer;
  end;
  TDigits = set of 0..9;
  TValues = array [1..10] of Integer;
  PPoint = ^TPoint;
  TNotify = procedure (Sender: TObject) of object;
  IShape = interface
    function Area: Double;
  end;
  TShape = class (TObject, IShape)
  private
    FName: string;
    FPoints: TValues;
  protected
    function GetName: string; virtual;
  public
    constructor Create (const AName: string);
    destructor Destroy; override;
    function Area: Double; virtual; abstract;
    property Name: string read GetName write FName;
  end;
  TShapeClass = class of TShape;

const
  Origin: TPoint = (X: 0; Y: 0);
  Mask = $FF;

implementation

constructor TShape.Create (const AName: string);
begin
  inherited Create;
  FName := AName
end;

destructor TShape.Destroy;
begin
  inherited;
end;

function TShape.GetName: string;
var
  I: Integer;
  P: TPoint;
begin
  Result := FName;
  for I := 1 to 10 do
    FPoints [I] := I * 2;
  with P do
  begin
    X := 1;
    Y := 2
  end;
  case P.X of
    0: Result := '';
    1..5: Result := Result + '!';
  else
    Result := Result + '?'
  end;
  repeat
    Dec (I)
  until I < 0;
  try
    if not (I in [1, 2, 3]) then
      raise Exception.Create ('error');
  except
    on E: Exception do
      Result := E.Message;
  end;
end;

end.
