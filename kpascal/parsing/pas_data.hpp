#ifndef PAS_DATA_HPP
#define PAS_DATA_HPP

#include <string>
#include <vector>
using std::string;
using std::vector;
#include "sequence.h"
#include "pas_decl.h"

OPEN_NAMESPACE

class CmmBasic;
class TExpr;
class TLabelIdent;
class TQualName;
class TContName;
class TType;
class TAliasType;
class TStringType;
class TFileType;
class TInxItem;
class TInxList;
class TArgItem;
class TArgSect;
class TElemSect;
class TElemItem;
class TStructItem;
class TStructSect;
class TIdentExpr;
class TIntValueExpr;
class TFltValueExpr;
class TStrValueExpr;
class TNilExpr;
class TStructExpr;
class TCtrlCharExpr;
class TNotExpr;
class TPlusExpr;
class TMinusExpr;
class TAdrExpr;
class TSetExpr;
class TSuperExpr;
class TDirectiveExpr;
class TStringExpr;
class TIndexExpr;
class TCallExpr;
class TDerefExpr;
class TFieldExpr;
class TStat;
class TGotoStat;
class TBlockStat;
class TStatSeq;
class TIfStat;
class TCaseStat;
class TCaseSect;
class TCaseItem;
class TWhileStat;
class TRepeatStat;
class TForStat;
class TWithStat;
class TWithSect;
class TWithItem;
class TRaiseStat;
class TTryStat;
class TFinallyPart;
class TExceptPart;
class TOnSect;
class TOnItem;
class TEmptyStat;
class TAssignStat;
class TCallStat;
class TLabeledTStat;
class TParamIdent;
class TParamItem;
class TParamSect;
class TClassType;
class TInterfaceType;
class TInterfaceSect;
class TIntefaceItem;
class TComponetsSect;
class TComponentsItem;
class TDeclGroup;
class TDeclSect;
class TFieldItem;
class TFieldDecl;
class TProcDecl;
class TPropertyDecl;
class TEnumType;
class TEnumSect;
class TEnumItem;
class TArrayType;
class TIndexTypeSect;
class TIndexTypeItem;
class TRecordType;
class TFieldDeclGroup;
class TPointerType;
class TSetType;
class TClassOfType;
class TProcType;
class TSubrangeType;
class TLabelDecl;
class TLabelSect;
class TConstDecl;
class TConstSect;
class TTypeDecl;
class TTypeSect;
class TVarItem;
class TVarDecl;
class TVarSect;
class TImportItem;
class TImportSect;
class TModule;
class TUnitModule;
class TProgramModule;
class TLibraryModule;
class TTermExpr;
class TSimpleExpr;
class TCompleteExpr;

class PropertyIfc;
class TreeIfc;

typedef int CmmSymbol;

enum TExprKind
{
   IdentExp,
   DirectiveExp,
   MulExp,
   RDivExp,
   DivExp,
   ModExp,
   ShlExp,
   ShrExp,
   AndExp,
   AsExp,
   AddExp,
   SubExp,
   OrExp,
   XorExp,
   EqExp,
   NeExp,
   LtExp,
   GtExp,
   LeExp,
   GeExp,
   InExp,
   IsExp
};

string toTExprKind (TExprKind value);

enum TDirectiveExpr_directive
{
   ReadDirective,
   WriteDirective,
   DefaultDirective
};

string toTDirectiveExpr_directive (TDirectiveExpr_directive value);

enum TParamItem_mode
{
   VarParam,
   ConstParam,
   OutParam,
   ValueParam
};

string toTParamItem_mode (TParamItem_mode value);

enum TComponentsItem_acs
{
   PrivateAccess,
   ProtectedAccess,
   PublicAccess,
   PublishedAccess,
   AutomatedAccess
};

string toTComponentsItem_acs (TComponentsItem_acs value);

enum TProcDecl_style
{
   ProcedureStyle,
   FunctionStyle,
   ConstructorStyle,
   DestructorStyle
};

string toTProcDecl_style (TProcDecl_style value);

enum TProcType_style
{
   ProcedureTypeStyle,
   FunctionTypeStyle
};

string toTProcType_style (TProcType_style value);

enum TProcType_call_conv
{
   RegisterCall,
   PascalCall,
   CdeclCall,
   StdcallCall,
   SafecallCall
};

string toTProcType_call_conv (TProcType_call_conv value);

class CmmBasic
{
public:
   int src_file;
   int src_line;
   int src_col;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBasic ();
   virtual TExpr * conv_TExpr ();
   virtual TExpr * toTExpr ();
   virtual TLabelIdent * conv_TLabelIdent ();
   virtual TLabelIdent * toTLabelIdent ();
   virtual TQualName * conv_TQualName ();
   virtual TQualName * toTQualName ();
   virtual TContName * conv_TContName ();
   virtual TContName * toTContName ();
   virtual TType * conv_TType ();
   virtual TType * toTType ();
   virtual TAliasType * conv_TAliasType ();
   virtual TAliasType * toTAliasType ();
   virtual TStringType * conv_TStringType ();
   virtual TStringType * toTStringType ();
   virtual TFileType * conv_TFileType ();
   virtual TFileType * toTFileType ();
   virtual TInxItem * conv_TInxItem ();
   virtual TInxItem * toTInxItem ();
   virtual TInxList * conv_TInxList ();
   virtual TInxList * toTInxList ();
   virtual TArgItem * conv_TArgItem ();
   virtual TArgItem * toTArgItem ();
   virtual TArgSect * conv_TArgSect ();
   virtual TArgSect * toTArgSect ();
   virtual TElemSect * conv_TElemSect ();
   virtual TElemSect * toTElemSect ();
   virtual TElemItem * conv_TElemItem ();
   virtual TElemItem * toTElemItem ();
   virtual TStructItem * conv_TStructItem ();
   virtual TStructItem * toTStructItem ();
   virtual TStructSect * conv_TStructSect ();
   virtual TStructSect * toTStructSect ();
   virtual TIdentExpr * conv_TIdentExpr ();
   virtual TIdentExpr * toTIdentExpr ();
   virtual TIntValueExpr * conv_TIntValueExpr ();
   virtual TIntValueExpr * toTIntValueExpr ();
   virtual TFltValueExpr * conv_TFltValueExpr ();
   virtual TFltValueExpr * toTFltValueExpr ();
   virtual TStrValueExpr * conv_TStrValueExpr ();
   virtual TStrValueExpr * toTStrValueExpr ();
   virtual TNilExpr * conv_TNilExpr ();
   virtual TNilExpr * toTNilExpr ();
   virtual TStructExpr * conv_TStructExpr ();
   virtual TStructExpr * toTStructExpr ();
   virtual TCtrlCharExpr * conv_TCtrlCharExpr ();
   virtual TCtrlCharExpr * toTCtrlCharExpr ();
   virtual TNotExpr * conv_TNotExpr ();
   virtual TNotExpr * toTNotExpr ();
   virtual TPlusExpr * conv_TPlusExpr ();
   virtual TPlusExpr * toTPlusExpr ();
   virtual TMinusExpr * conv_TMinusExpr ();
   virtual TMinusExpr * toTMinusExpr ();
   virtual TAdrExpr * conv_TAdrExpr ();
   virtual TAdrExpr * toTAdrExpr ();
   virtual TSetExpr * conv_TSetExpr ();
   virtual TSetExpr * toTSetExpr ();
   virtual TSuperExpr * conv_TSuperExpr ();
   virtual TSuperExpr * toTSuperExpr ();
   virtual TDirectiveExpr * conv_TDirectiveExpr ();
   virtual TDirectiveExpr * toTDirectiveExpr ();
   virtual TStringExpr * conv_TStringExpr ();
   virtual TStringExpr * toTStringExpr ();
   virtual TIndexExpr * conv_TIndexExpr ();
   virtual TIndexExpr * toTIndexExpr ();
   virtual TCallExpr * conv_TCallExpr ();
   virtual TCallExpr * toTCallExpr ();
   virtual TDerefExpr * conv_TDerefExpr ();
   virtual TDerefExpr * toTDerefExpr ();
   virtual TFieldExpr * conv_TFieldExpr ();
   virtual TFieldExpr * toTFieldExpr ();
   virtual TStat * conv_TStat ();
   virtual TStat * toTStat ();
   virtual TGotoStat * conv_TGotoStat ();
   virtual TGotoStat * toTGotoStat ();
   virtual TBlockStat * conv_TBlockStat ();
   virtual TBlockStat * toTBlockStat ();
   virtual TStatSeq * conv_TStatSeq ();
   virtual TStatSeq * toTStatSeq ();
   virtual TIfStat * conv_TIfStat ();
   virtual TIfStat * toTIfStat ();
   virtual TCaseStat * conv_TCaseStat ();
   virtual TCaseStat * toTCaseStat ();
   virtual TCaseSect * conv_TCaseSect ();
   virtual TCaseSect * toTCaseSect ();
   virtual TCaseItem * conv_TCaseItem ();
   virtual TCaseItem * toTCaseItem ();
   virtual TWhileStat * conv_TWhileStat ();
   virtual TWhileStat * toTWhileStat ();
   virtual TRepeatStat * conv_TRepeatStat ();
   virtual TRepeatStat * toTRepeatStat ();
   virtual TForStat * conv_TForStat ();
   virtual TForStat * toTForStat ();
   virtual TWithStat * conv_TWithStat ();
   virtual TWithStat * toTWithStat ();
   virtual TWithSect * conv_TWithSect ();
   virtual TWithSect * toTWithSect ();
   virtual TWithItem * conv_TWithItem ();
   virtual TWithItem * toTWithItem ();
   virtual TRaiseStat * conv_TRaiseStat ();
   virtual TRaiseStat * toTRaiseStat ();
   virtual TTryStat * conv_TTryStat ();
   virtual TTryStat * toTTryStat ();
   virtual TFinallyPart * conv_TFinallyPart ();
   virtual TFinallyPart * toTFinallyPart ();
   virtual TExceptPart * conv_TExceptPart ();
   virtual TExceptPart * toTExceptPart ();
   virtual TOnSect * conv_TOnSect ();
   virtual TOnSect * toTOnSect ();
   virtual TOnItem * conv_TOnItem ();
   virtual TOnItem * toTOnItem ();
   virtual TEmptyStat * conv_TEmptyStat ();
   virtual TEmptyStat * toTEmptyStat ();
   virtual TAssignStat * conv_TAssignStat ();
   virtual TAssignStat * toTAssignStat ();
   virtual TCallStat * conv_TCallStat ();
   virtual TCallStat * toTCallStat ();
   virtual TLabeledTStat * conv_TLabeledTStat ();
   virtual TLabeledTStat * toTLabeledTStat ();
   virtual TParamIdent * conv_TParamIdent ();
   virtual TParamIdent * toTParamIdent ();
   virtual TParamItem * conv_TParamItem ();
   virtual TParamItem * toTParamItem ();
   virtual TParamSect * conv_TParamSect ();
   virtual TParamSect * toTParamSect ();
   virtual TClassType * conv_TClassType ();
   virtual TClassType * toTClassType ();
   virtual TInterfaceType * conv_TInterfaceType ();
   virtual TInterfaceType * toTInterfaceType ();
   virtual TInterfaceSect * conv_TInterfaceSect ();
   virtual TInterfaceSect * toTInterfaceSect ();
   virtual TIntefaceItem * conv_TIntefaceItem ();
   virtual TIntefaceItem * toTIntefaceItem ();
   virtual TComponetsSect * conv_TComponetsSect ();
   virtual TComponetsSect * toTComponetsSect ();
   virtual TComponentsItem * conv_TComponentsItem ();
   virtual TComponentsItem * toTComponentsItem ();
   virtual TDeclGroup * conv_TDeclGroup ();
   virtual TDeclGroup * toTDeclGroup ();
   virtual TDeclSect * conv_TDeclSect ();
   virtual TDeclSect * toTDeclSect ();
   virtual TFieldItem * conv_TFieldItem ();
   virtual TFieldItem * toTFieldItem ();
   virtual TFieldDecl * conv_TFieldDecl ();
   virtual TFieldDecl * toTFieldDecl ();
   virtual TProcDecl * conv_TProcDecl ();
   virtual TProcDecl * toTProcDecl ();
   virtual TPropertyDecl * conv_TPropertyDecl ();
   virtual TPropertyDecl * toTPropertyDecl ();
   virtual TEnumType * conv_TEnumType ();
   virtual TEnumType * toTEnumType ();
   virtual TEnumSect * conv_TEnumSect ();
   virtual TEnumSect * toTEnumSect ();
   virtual TEnumItem * conv_TEnumItem ();
   virtual TEnumItem * toTEnumItem ();
   virtual TArrayType * conv_TArrayType ();
   virtual TArrayType * toTArrayType ();
   virtual TIndexTypeSect * conv_TIndexTypeSect ();
   virtual TIndexTypeSect * toTIndexTypeSect ();
   virtual TIndexTypeItem * conv_TIndexTypeItem ();
   virtual TIndexTypeItem * toTIndexTypeItem ();
   virtual TRecordType * conv_TRecordType ();
   virtual TRecordType * toTRecordType ();
   virtual TFieldDeclGroup * conv_TFieldDeclGroup ();
   virtual TFieldDeclGroup * toTFieldDeclGroup ();
   virtual TPointerType * conv_TPointerType ();
   virtual TPointerType * toTPointerType ();
   virtual TSetType * conv_TSetType ();
   virtual TSetType * toTSetType ();
   virtual TClassOfType * conv_TClassOfType ();
   virtual TClassOfType * toTClassOfType ();
   virtual TProcType * conv_TProcType ();
   virtual TProcType * toTProcType ();
   virtual TSubrangeType * conv_TSubrangeType ();
   virtual TSubrangeType * toTSubrangeType ();
   virtual TLabelDecl * conv_TLabelDecl ();
   virtual TLabelDecl * toTLabelDecl ();
   virtual TLabelSect * conv_TLabelSect ();
   virtual TLabelSect * toTLabelSect ();
   virtual TConstDecl * conv_TConstDecl ();
   virtual TConstDecl * toTConstDecl ();
   virtual TConstSect * conv_TConstSect ();
   virtual TConstSect * toTConstSect ();
   virtual TTypeDecl * conv_TTypeDecl ();
   virtual TTypeDecl * toTTypeDecl ();
   virtual TTypeSect * conv_TTypeSect ();
   virtual TTypeSect * toTTypeSect ();
   virtual TVarItem * conv_TVarItem ();
   virtual TVarItem * toTVarItem ();
   virtual TVarDecl * conv_TVarDecl ();
   virtual TVarDecl * toTVarDecl ();
   virtual TVarSect * conv_TVarSect ();
   virtual TVarSect * toTVarSect ();
   virtual TImportItem * conv_TImportItem ();
   virtual TImportItem * toTImportItem ();
   virtual TImportSect * conv_TImportSect ();
   virtual TImportSect * toTImportSect ();
   virtual TModule * conv_TModule ();
   virtual TModule * toTModule ();
   virtual TUnitModule * conv_TUnitModule ();
   virtual TUnitModule * toTUnitModule ();
   virtual TProgramModule * conv_TProgramModule ();
   virtual TProgramModule * toTProgramModule ();
   virtual TLibraryModule * conv_TLibraryModule ();
   virtual TLibraryModule * toTLibraryModule ();
   virtual TTermExpr * conv_TTermExpr ();
   virtual TTermExpr * toTTermExpr ();
   virtual TSimpleExpr * conv_TSimpleExpr ();
   virtual TSimpleExpr * toTSimpleExpr ();
   virtual TCompleteExpr * conv_TCompleteExpr ();
   virtual TCompleteExpr * toTCompleteExpr ();
   virtual CmmBasic * conv_CmmBasic ();
   virtual CmmBasic * toBasic ();
};

class TExpr : public CmmBasic
{
public:
   TExprKind fce;

      TStructExpr * up = nullptr;
      TExpr * prev = nullptr;
      TExpr * next = nullptr;
      void insertBefore (TExpr * item);
      void insertAfter (TExpr * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TExpr ();
   virtual TExpr * conv_TExpr ();
   virtual TExpr * toTExpr ();
};

class TLabelIdent : public CmmBasic
{
public:
   string id;
   string num;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TLabelIdent ();
   virtual TLabelIdent * conv_TLabelIdent ();
   virtual TLabelIdent * toTLabelIdent ();
};

class TQualName : public CmmBasic
{
public:
   string id;
   Sequence < TContName * > items;

      TContName * first = nullptr;
      TContName * last = nullptr;
      void syncItems ();
      void link_item (TContName * item, TContName * bef, TContName * aft);
      void insertFirst (TContName * item);
      void add (TContName * item);
      void removeItem (TContName * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TQualName ();
   virtual TQualName * conv_TQualName ();
   virtual TQualName * toTQualName ();
};

class TContName : public CmmBasic
{
public:
   string id;

      TQualName * up = nullptr;
      TContName * prev = nullptr;
      TContName * next = nullptr;
      void insertBefore (TContName * item);
      void insertAfter (TContName * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TContName ();
   virtual TContName * conv_TContName ();
   virtual TContName * toTContName ();
};

class TType : public CmmBasic
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TType ();
   virtual TType * conv_TType ();
   virtual TType * toTType ();
};

class TAliasType : public TType
{
public:
   TQualName * alias_name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TAliasType ();
   virtual TAliasType * conv_TAliasType ();
   virtual TAliasType * toTAliasType ();
};

class TStringType : public TType
{
public:
   TExpr * lim;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStringType ();
   virtual TStringType * conv_TStringType ();
   virtual TStringType * toTStringType ();
};

class TFileType : public TType
{
public:
   TType * elem;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFileType ();
   virtual TFileType * conv_TFileType ();
   virtual TFileType * toTFileType ();
};

class TInxItem : public CmmBasic
{
public:
   TExpr * value;

      TInxList * up = nullptr;
      TInxItem * prev = nullptr;
      TInxItem * next = nullptr;
      void insertBefore (TInxItem * item);
      void insertAfter (TInxItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TInxItem ();
   virtual TInxItem * conv_TInxItem ();
   virtual TInxItem * toTInxItem ();
};

class TInxList : public CmmBasic
{
public:
   Sequence < TInxItem * > items;

      TInxItem * first = nullptr;
      TInxItem * last = nullptr;
      void syncItems ();
      void link_item (TInxItem * item, TInxItem * bef, TInxItem * aft);
      void insertFirst (TInxItem * item);
      void add (TInxItem * item);
      void removeItem (TInxItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TInxList ();
   virtual TInxList * conv_TInxList ();
   virtual TInxList * toTInxList ();
};

class TArgItem : public CmmBasic
{
public:
   TExpr * value;
   TExpr * width;
   TExpr * digits;

      TArgSect * up = nullptr;
      TArgItem * prev = nullptr;
      TArgItem * next = nullptr;
      void insertBefore (TArgItem * item);
      void insertAfter (TArgItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TArgItem ();
   virtual TArgItem * conv_TArgItem ();
   virtual TArgItem * toTArgItem ();
};

class TArgSect : public CmmBasic
{
public:
   Sequence < TArgItem * > items;

      TArgItem * first = nullptr;
      TArgItem * last = nullptr;
      void syncItems ();
      void link_item (TArgItem * item, TArgItem * bef, TArgItem * aft);
      void insertFirst (TArgItem * item);
      void add (TArgItem * item);
      void removeItem (TArgItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TArgSect ();
   virtual TArgSect * conv_TArgSect ();
   virtual TArgSect * toTArgSect ();
};

class TElemSect : public CmmBasic
{
public:
   Sequence < TElemItem * > items;

      TElemItem * first = nullptr;
      TElemItem * last = nullptr;
      void syncItems ();
      void link_item (TElemItem * item, TElemItem * bef, TElemItem * aft);
      void insertFirst (TElemItem * item);
      void add (TElemItem * item);
      void removeItem (TElemItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TElemSect ();
   virtual TElemSect * conv_TElemSect ();
   virtual TElemSect * toTElemSect ();
};

class TElemItem : public CmmBasic
{
public:
   TExpr * low;
   TExpr * high;

      TElemSect * up = nullptr;
      TElemItem * prev = nullptr;
      TElemItem * next = nullptr;
      void insertBefore (TElemItem * item);
      void insertAfter (TElemItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TElemItem ();
   virtual TElemItem * conv_TElemItem ();
   virtual TElemItem * toTElemItem ();
};

class TStructItem : public CmmBasic
{
public:
   string name;
   TExpr * value;

      TStructSect * up = nullptr;
      TStructItem * prev = nullptr;
      TStructItem * next = nullptr;
      void insertBefore (TStructItem * item);
      void insertAfter (TStructItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStructItem ();
   virtual TStructItem * conv_TStructItem ();
   virtual TStructItem * toTStructItem ();
};

class TStructSect : public CmmBasic
{
public:
   Sequence < TStructItem * > items;

      TStructItem * first = nullptr;
      TStructItem * last = nullptr;
      void syncItems ();
      void link_item (TStructItem * item, TStructItem * bef, TStructItem * aft);
      void insertFirst (TStructItem * item);
      void add (TStructItem * item);
      void removeItem (TStructItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStructSect ();
   virtual TStructSect * conv_TStructSect ();
   virtual TStructSect * toTStructSect ();
};

class TIdentExpr : public TExpr
{
public:
   string name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIdentExpr ();
   virtual TIdentExpr * conv_TIdentExpr ();
   virtual TIdentExpr * toTIdentExpr ();
};

class TIntValueExpr : public TExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIntValueExpr ();
   virtual TIntValueExpr * conv_TIntValueExpr ();
   virtual TIntValueExpr * toTIntValueExpr ();
};

class TFltValueExpr : public TExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFltValueExpr ();
   virtual TFltValueExpr * conv_TFltValueExpr ();
   virtual TFltValueExpr * toTFltValueExpr ();
};

class TStrValueExpr : public TExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStrValueExpr ();
   virtual TStrValueExpr * conv_TStrValueExpr ();
   virtual TStrValueExpr * toTStrValueExpr ();
};

class TNilExpr : public TExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TNilExpr ();
   virtual TNilExpr * conv_TNilExpr ();
   virtual TNilExpr * toTNilExpr ();
};

class TStructExpr : public TExpr
{
public:
   TStructSect * fields;
   TExpr * value;
   Sequence < TExpr * > items;

      TExpr * first = nullptr;
      TExpr * last = nullptr;
      void syncItems ();
      void link_item (TExpr * item, TExpr * bef, TExpr * aft);
      void insertFirst (TExpr * item);
      void add (TExpr * item);
      void removeItem (TExpr * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStructExpr ();
   virtual TStructExpr * conv_TStructExpr ();
   virtual TStructExpr * toTStructExpr ();
};

class TCtrlCharExpr : public TExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCtrlCharExpr ();
   virtual TCtrlCharExpr * conv_TCtrlCharExpr ();
   virtual TCtrlCharExpr * toTCtrlCharExpr ();
};

class TNotExpr : public TExpr
{
public:
   TExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TNotExpr ();
   virtual TNotExpr * conv_TNotExpr ();
   virtual TNotExpr * toTNotExpr ();
};

class TPlusExpr : public TExpr
{
public:
   TExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TPlusExpr ();
   virtual TPlusExpr * conv_TPlusExpr ();
   virtual TPlusExpr * toTPlusExpr ();
};

class TMinusExpr : public TExpr
{
public:
   TExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TMinusExpr ();
   virtual TMinusExpr * conv_TMinusExpr ();
   virtual TMinusExpr * toTMinusExpr ();
};

class TAdrExpr : public TExpr
{
public:
   TExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TAdrExpr ();
   virtual TAdrExpr * conv_TAdrExpr ();
   virtual TAdrExpr * toTAdrExpr ();
};

class TSetExpr : public TExpr
{
public:
   TElemSect * list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TSetExpr ();
   virtual TSetExpr * conv_TSetExpr ();
   virtual TSetExpr * toTSetExpr ();
};

class TSuperExpr : public TExpr
{
public:
   string name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TSuperExpr ();
   virtual TSuperExpr * conv_TSuperExpr ();
   virtual TSuperExpr * toTSuperExpr ();
};

class TDirectiveExpr : public TExpr
{
public:
   TDirectiveExpr_directive directive;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TDirectiveExpr ();
   virtual TDirectiveExpr * conv_TDirectiveExpr ();
   virtual TDirectiveExpr * toTDirectiveExpr ();
};

class TStringExpr : public TExpr
{
public:
   TExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStringExpr ();
   virtual TStringExpr * conv_TStringExpr ();
   virtual TStringExpr * toTStringExpr ();
};

class TIndexExpr : public TExpr
{
public:
   TExpr * left;
   TInxList * list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIndexExpr ();
   virtual TIndexExpr * conv_TIndexExpr ();
   virtual TIndexExpr * toTIndexExpr ();
};

class TCallExpr : public TExpr
{
public:
   TExpr * func;
   TArgSect * list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCallExpr ();
   virtual TCallExpr * conv_TCallExpr ();
   virtual TCallExpr * toTCallExpr ();
};

class TDerefExpr : public TExpr
{
public:
   TExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TDerefExpr ();
   virtual TDerefExpr * conv_TDerefExpr ();
   virtual TDerefExpr * toTDerefExpr ();
};

class TFieldExpr : public TExpr
{
public:
   TExpr * param;
   string name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFieldExpr ();
   virtual TFieldExpr * conv_TFieldExpr ();
   virtual TFieldExpr * toTFieldExpr ();
};

class TStat : public CmmBasic
{
public:

      TStatSeq * up = nullptr;
      TStat * prev = nullptr;
      TStat * next = nullptr;
      void insertBefore (TStat * item);
      void insertAfter (TStat * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStat ();
   virtual TStat * conv_TStat ();
   virtual TStat * toTStat ();
};

class TGotoStat : public TStat
{
public:
   TLabelIdent * goto_lab;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TGotoStat ();
   virtual TGotoStat * conv_TGotoStat ();
   virtual TGotoStat * toTGotoStat ();
};

class TBlockStat : public TStat
{
public:
   TStatSeq * body_seq;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TBlockStat ();
   virtual TBlockStat * conv_TBlockStat ();
   virtual TBlockStat * toTBlockStat ();
};

class TStatSeq : public CmmBasic
{
public:
   Sequence < TStat * > items;

      TStat * first = nullptr;
      TStat * last = nullptr;
      void syncItems ();
      void link_item (TStat * item, TStat * bef, TStat * aft);
      void insertFirst (TStat * item);
      void add (TStat * item);
      void removeItem (TStat * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TStatSeq ();
   virtual TStatSeq * conv_TStatSeq ();
   virtual TStatSeq * toTStatSeq ();
};

class TIfStat : public TStat
{
public:
   TExpr * cond_expr;
   TStat * then_stat;
   TStat * else_stat;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIfStat ();
   virtual TIfStat * conv_TIfStat ();
   virtual TIfStat * toTIfStat ();
};

class TCaseStat : public TStat
{
public:
   TExpr * case_expr;
   TCaseSect * case_list;
   TStatSeq * else_seq;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCaseStat ();
   virtual TCaseStat * conv_TCaseStat ();
   virtual TCaseStat * toTCaseStat ();
};

class TCaseSect : public CmmBasic
{
public:
   Sequence < TCaseItem * > items;

      TCaseItem * first = nullptr;
      TCaseItem * last = nullptr;
      void syncItems ();
      void link_item (TCaseItem * item, TCaseItem * bef, TCaseItem * aft);
      void insertFirst (TCaseItem * item);
      void add (TCaseItem * item);
      void removeItem (TCaseItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCaseSect ();
   virtual TCaseSect * conv_TCaseSect ();
   virtual TCaseSect * toTCaseSect ();
};

class TCaseItem : public CmmBasic
{
public:
   TElemSect * sel_list;
   TStat * sel_stat;

      TCaseSect * up = nullptr;
      TCaseItem * prev = nullptr;
      TCaseItem * next = nullptr;
      void insertBefore (TCaseItem * item);
      void insertAfter (TCaseItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCaseItem ();
   virtual TCaseItem * conv_TCaseItem ();
   virtual TCaseItem * toTCaseItem ();
};

class TWhileStat : public TStat
{
public:
   TExpr * cond_expr;
   TStat * body_stat;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TWhileStat ();
   virtual TWhileStat * conv_TWhileStat ();
   virtual TWhileStat * toTWhileStat ();
};

class TRepeatStat : public TStat
{
public:
   TStatSeq * body_seq;
   TExpr * until_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TRepeatStat ();
   virtual TRepeatStat * conv_TRepeatStat ();
   virtual TRepeatStat * toTRepeatStat ();
};

class TForStat : public TStat
{
public:
   TExpr * var_expr;
   TExpr * from_expr;
   bool incr;
   TExpr * to_expr;
   TStat * body_stat;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TForStat ();
   virtual TForStat * conv_TForStat ();
   virtual TForStat * toTForStat ();
};

class TWithStat : public TStat
{
public:
   TWithSect * with_list;
   TStat * body_stat;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TWithStat ();
   virtual TWithStat * conv_TWithStat ();
   virtual TWithStat * toTWithStat ();
};

class TWithSect : public CmmBasic
{
public:
   Sequence < TWithItem * > items;

      TWithItem * first = nullptr;
      TWithItem * last = nullptr;
      void syncItems ();
      void link_item (TWithItem * item, TWithItem * bef, TWithItem * aft);
      void insertFirst (TWithItem * item);
      void add (TWithItem * item);
      void removeItem (TWithItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TWithSect ();
   virtual TWithSect * conv_TWithSect ();
   virtual TWithSect * toTWithSect ();
};

class TWithItem : public CmmBasic
{
public:
   TExpr * expr;

      TWithSect * up = nullptr;
      TWithItem * prev = nullptr;
      TWithItem * next = nullptr;
      void insertBefore (TWithItem * item);
      void insertAfter (TWithItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TWithItem ();
   virtual TWithItem * conv_TWithItem ();
   virtual TWithItem * toTWithItem ();
};

class TRaiseStat : public TStat
{
public:
   TExpr * raise_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TRaiseStat ();
   virtual TRaiseStat * conv_TRaiseStat ();
   virtual TRaiseStat * toTRaiseStat ();
};

class TTryStat : public TStat
{
public:
   TStatSeq * body_seq;
   TFinallyPart * finally_branch;
   TExceptPart * except_branch;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TTryStat ();
   virtual TTryStat * conv_TTryStat ();
   virtual TTryStat * toTTryStat ();
};

class TFinallyPart : public CmmBasic
{
public:
   TStatSeq * finally_seq;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFinallyPart ();
   virtual TFinallyPart * conv_TFinallyPart ();
   virtual TFinallyPart * toTFinallyPart ();
};

class TExceptPart : public CmmBasic
{
public:
   TOnSect * on_list;
   TStatSeq * else_seq;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TExceptPart ();
   virtual TExceptPart * conv_TExceptPart ();
   virtual TExceptPart * toTExceptPart ();
};

class TOnSect : public CmmBasic
{
public:
   Sequence < TOnItem * > items;
   bool semicolon;

      TOnItem * first = nullptr;
      TOnItem * last = nullptr;
      void syncItems ();
      void link_item (TOnItem * item, TOnItem * bef, TOnItem * aft);
      void insertFirst (TOnItem * item);
      void add (TOnItem * item);
      void removeItem (TOnItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TOnSect ();
   virtual TOnSect * conv_TOnSect ();
   virtual TOnSect * toTOnSect ();
};

class TOnItem : public CmmBasic
{
public:
   string on_ident;
   TType * on_type;
   TStat * body_stat;

      TOnSect * up = nullptr;
      TOnItem * prev = nullptr;
      TOnItem * next = nullptr;
      void insertBefore (TOnItem * item);
      void insertAfter (TOnItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TOnItem ();
   virtual TOnItem * conv_TOnItem ();
   virtual TOnItem * toTOnItem ();
};

class TEmptyStat : public TStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TEmptyStat ();
   virtual TEmptyStat * conv_TEmptyStat ();
   virtual TEmptyStat * toTEmptyStat ();
};

class TAssignStat : public TStat
{
public:
   TExpr * left_expr;
   TExpr * right_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TAssignStat ();
   virtual TAssignStat * conv_TAssignStat ();
   virtual TAssignStat * toTAssignStat ();
};

class TCallStat : public TStat
{
public:
   TExpr * call_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCallStat ();
   virtual TCallStat * conv_TCallStat ();
   virtual TCallStat * toTCallStat ();
};

class TLabeledTStat : public TStat
{
public:
   TLabelIdent * lab;
   TStat * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TLabeledTStat ();
   virtual TLabeledTStat * conv_TLabeledTStat ();
   virtual TLabeledTStat * toTLabeledTStat ();
};

class TParamIdent : public CmmBasic
{
public:
   string name;

      TParamItem * up = nullptr;
      TParamIdent * prev = nullptr;
      TParamIdent * next = nullptr;
      void insertBefore (TParamIdent * item);
      void insertAfter (TParamIdent * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TParamIdent ();
   virtual TParamIdent * conv_TParamIdent ();
   virtual TParamIdent * toTParamIdent ();
};

class TParamItem : public CmmBasic
{
public:
   TParamItem_mode mode;
   Sequence < TParamIdent * > items;
   TType * typ;
   TExpr * ini;

      TParamIdent * first = nullptr;
      TParamIdent * last = nullptr;
      void syncItems ();
      void link_item (TParamIdent * item, TParamIdent * bef, TParamIdent * aft);
      void insertFirst (TParamIdent * item);
      void add (TParamIdent * item);
      void removeItem (TParamIdent * item);
      void removeAll ();

      TParamSect * up = nullptr;
      TParamItem * prev = nullptr;
      TParamItem * next = nullptr;
      void insertBefore (TParamItem * item);
      void insertAfter (TParamItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TParamItem ();
   virtual TParamItem * conv_TParamItem ();
   virtual TParamItem * toTParamItem ();
};

class TParamSect : public CmmBasic
{
public:
   Sequence < TParamItem * > items;

      TParamItem * first = nullptr;
      TParamItem * last = nullptr;
      void syncItems ();
      void link_item (TParamItem * item, TParamItem * bef, TParamItem * aft);
      void insertFirst (TParamItem * item);
      void add (TParamItem * item);
      void removeItem (TParamItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TParamSect ();
   virtual TParamSect * conv_TParamSect ();
   virtual TParamSect * toTParamSect ();
};

class TClassType : public TType
{
public:
   TType * parent;
   TInterfaceSect * ifc_list;
   TComponetsSect * components;
   bool with_body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TClassType ();
   virtual TClassType * conv_TClassType ();
   virtual TClassType * toTClassType ();
};

class TInterfaceType : public TType
{
public:
   TInterfaceSect * ifc_list;
   TComponetsSect * components;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TInterfaceType ();
   virtual TInterfaceType * conv_TInterfaceType ();
   virtual TInterfaceType * toTInterfaceType ();
};

class TInterfaceSect : public CmmBasic
{
public:
   Sequence < TIntefaceItem * > items;

      TIntefaceItem * first = nullptr;
      TIntefaceItem * last = nullptr;
      void syncItems ();
      void link_item (TIntefaceItem * item, TIntefaceItem * bef, TIntefaceItem * aft);
      void insertFirst (TIntefaceItem * item);
      void add (TIntefaceItem * item);
      void removeItem (TIntefaceItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TInterfaceSect ();
   virtual TInterfaceSect * conv_TInterfaceSect ();
   virtual TInterfaceSect * toTInterfaceSect ();
};

class TIntefaceItem : public CmmBasic
{
public:
   TType * ifc;

      TInterfaceSect * up = nullptr;
      TIntefaceItem * prev = nullptr;
      TIntefaceItem * next = nullptr;
      void insertBefore (TIntefaceItem * item);
      void insertAfter (TIntefaceItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIntefaceItem ();
   virtual TIntefaceItem * conv_TIntefaceItem ();
   virtual TIntefaceItem * toTIntefaceItem ();
};

class TComponetsSect : public CmmBasic
{
public:
   Sequence < TComponentsItem * > items;

      TComponentsItem * first = nullptr;
      TComponentsItem * last = nullptr;
      void syncItems ();
      void link_item (TComponentsItem * item, TComponentsItem * bef, TComponentsItem * aft);
      void insertFirst (TComponentsItem * item);
      void add (TComponentsItem * item);
      void removeItem (TComponentsItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TComponetsSect ();
   virtual TComponetsSect * conv_TComponetsSect ();
   virtual TComponetsSect * toTComponetsSect ();
};

class TComponentsItem : public CmmBasic
{
public:
   TComponentsItem_acs acs;
   TDeclGroup * members;

      TComponetsSect * up = nullptr;
      TComponentsItem * prev = nullptr;
      TComponentsItem * next = nullptr;
      void insertBefore (TComponentsItem * item);
      void insertAfter (TComponentsItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TComponentsItem ();
   virtual TComponentsItem * conv_TComponentsItem ();
   virtual TComponentsItem * toTComponentsItem ();
};

class TDeclGroup : public CmmBasic
{
public:
   Sequence < TDeclSect * > items;

      TDeclSect * first = nullptr;
      TDeclSect * last = nullptr;
      void syncItems ();
      void link_item (TDeclSect * item, TDeclSect * bef, TDeclSect * aft);
      void insertFirst (TDeclSect * item);
      void add (TDeclSect * item);
      void removeItem (TDeclSect * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TDeclGroup ();
   virtual TDeclGroup * conv_TDeclGroup ();
   virtual TDeclGroup * toTDeclGroup ();
};

class TDeclSect : public CmmBasic
{
public:

      TDeclGroup * up = nullptr;
      TDeclSect * prev = nullptr;
      TDeclSect * next = nullptr;
      void insertBefore (TDeclSect * item);
      void insertAfter (TDeclSect * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TDeclSect ();
   virtual TDeclSect * conv_TDeclSect ();
   virtual TDeclSect * toTDeclSect ();
};

class TFieldItem : public CmmBasic
{
public:
   string name;

      TFieldDecl * up = nullptr;
      TFieldItem * prev = nullptr;
      TFieldItem * next = nullptr;
      void insertBefore (TFieldItem * item);
      void insertAfter (TFieldItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFieldItem ();
   virtual TFieldItem * conv_TFieldItem ();
   virtual TFieldItem * toTFieldItem ();
};

class TFieldDecl : public TDeclSect
{
public:
   Sequence < TFieldItem * > items;
   TType * typ;

      TFieldItem * first = nullptr;
      TFieldItem * last = nullptr;
      void syncItems ();
      void link_item (TFieldItem * item, TFieldItem * bef, TFieldItem * aft);
      void insertFirst (TFieldItem * item);
      void add (TFieldItem * item);
      void removeItem (TFieldItem * item);
      void removeAll ();

      TFieldDeclGroup * up = nullptr;
      TFieldDecl * prev = nullptr;
      TFieldDecl * next = nullptr;
      void insertBefore (TFieldDecl * item);
      void insertAfter (TFieldDecl * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFieldDecl ();
   virtual TFieldDecl * conv_TFieldDecl ();
   virtual TFieldDecl * toTFieldDecl ();
};

class TProcDecl : public TDeclSect
{
public:
   bool a_virtual;
   bool a_dynamic;
   bool a_override;
   bool a_abstract;
   bool a_static;
   TProcDecl_style style;
   TQualName * proc_name;
   TParamSect * param_list;
   TType * answer;
   bool a_forward;
   bool external_spec;
   bool a_inline;
   TDeclGroup * local;
   TStatSeq * body;
   bool a_external;
   TExpr * a_lib;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TProcDecl ();
   virtual TProcDecl * conv_TProcDecl ();
   virtual TProcDecl * toTProcDecl ();
};

class TPropertyDecl : public TDeclSect
{
public:
   string name;
   TParamSect * param_list;
   TType * typ;
   TExpr * a_read;
   TExpr * a_write;
   bool a_stored;
   bool a_default;
   bool a_nodefault;
   TInterfaceSect * a_implements;
   bool a_def_array;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TPropertyDecl ();
   virtual TPropertyDecl * conv_TPropertyDecl ();
   virtual TPropertyDecl * toTPropertyDecl ();
};

class TEnumType : public TType
{
public:
   TEnumSect * elements;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TEnumType ();
   virtual TEnumType * conv_TEnumType ();
   virtual TEnumType * toTEnumType ();
};

class TEnumSect : public CmmBasic
{
public:
   Sequence < TEnumItem * > items;

      TEnumItem * first = nullptr;
      TEnumItem * last = nullptr;
      void syncItems ();
      void link_item (TEnumItem * item, TEnumItem * bef, TEnumItem * aft);
      void insertFirst (TEnumItem * item);
      void add (TEnumItem * item);
      void removeItem (TEnumItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TEnumSect ();
   virtual TEnumSect * conv_TEnumSect ();
   virtual TEnumSect * toTEnumSect ();
};

class TEnumItem : public CmmBasic
{
public:
   string name;

      TEnumSect * up = nullptr;
      TEnumItem * prev = nullptr;
      TEnumItem * next = nullptr;
      void insertBefore (TEnumItem * item);
      void insertAfter (TEnumItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TEnumItem ();
   virtual TEnumItem * conv_TEnumItem ();
   virtual TEnumItem * toTEnumItem ();
};

class TArrayType : public TType
{
public:
   TIndexTypeSect * index_list;
   TType * elem;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TArrayType ();
   virtual TArrayType * conv_TArrayType ();
   virtual TArrayType * toTArrayType ();
};

class TIndexTypeSect : public CmmBasic
{
public:
   Sequence < TIndexTypeItem * > items;

      TIndexTypeItem * first = nullptr;
      TIndexTypeItem * last = nullptr;
      void syncItems ();
      void link_item (TIndexTypeItem * item, TIndexTypeItem * bef, TIndexTypeItem * aft);
      void insertFirst (TIndexTypeItem * item);
      void add (TIndexTypeItem * item);
      void removeItem (TIndexTypeItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIndexTypeSect ();
   virtual TIndexTypeSect * conv_TIndexTypeSect ();
   virtual TIndexTypeSect * toTIndexTypeSect ();
};

class TIndexTypeItem : public CmmBasic
{
public:
   TType * index;

      TIndexTypeSect * up = nullptr;
      TIndexTypeItem * prev = nullptr;
      TIndexTypeItem * next = nullptr;
      void insertBefore (TIndexTypeItem * item);
      void insertAfter (TIndexTypeItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TIndexTypeItem ();
   virtual TIndexTypeItem * conv_TIndexTypeItem ();
   virtual TIndexTypeItem * toTIndexTypeItem ();
};

class TRecordType : public TType
{
public:
   bool a_packed;
   TFieldDeclGroup * fields;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TRecordType ();
   virtual TRecordType * conv_TRecordType ();
   virtual TRecordType * toTRecordType ();
};

class TFieldDeclGroup : public CmmBasic
{
public:
   Sequence < TFieldDecl * > items;

      TFieldDecl * first = nullptr;
      TFieldDecl * last = nullptr;
      void syncItems ();
      void link_item (TFieldDecl * item, TFieldDecl * bef, TFieldDecl * aft);
      void insertFirst (TFieldDecl * item);
      void add (TFieldDecl * item);
      void removeItem (TFieldDecl * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TFieldDeclGroup ();
   virtual TFieldDeclGroup * conv_TFieldDeclGroup ();
   virtual TFieldDeclGroup * toTFieldDeclGroup ();
};

class TPointerType : public TType
{
public:
   TType * elem;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TPointerType ();
   virtual TPointerType * conv_TPointerType ();
   virtual TPointerType * toTPointerType ();
};

class TSetType : public TType
{
public:
   TType * elem;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TSetType ();
   virtual TSetType * conv_TSetType ();
   virtual TSetType * toTSetType ();
};

class TClassOfType : public TType
{
public:
   TType * elem;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TClassOfType ();
   virtual TClassOfType * conv_TClassOfType ();
   virtual TClassOfType * toTClassOfType ();
};

class TProcType : public TType
{
public:
   TProcType_style style;
   TParamSect * param_list;
   TType * answer;
   bool of_object;
   TProcType_call_conv call_conv;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TProcType ();
   virtual TProcType * conv_TProcType ();
   virtual TProcType * toTProcType ();
};

class TSubrangeType : public TType
{
public:
   TExpr * low;
   TExpr * high;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TSubrangeType ();
   virtual TSubrangeType * conv_TSubrangeType ();
   virtual TSubrangeType * toTSubrangeType ();
};

class TLabelDecl : public CmmBasic
{
public:
   TLabelIdent * name;

      TLabelSect * up = nullptr;
      TLabelDecl * prev = nullptr;
      TLabelDecl * next = nullptr;
      void insertBefore (TLabelDecl * item);
      void insertAfter (TLabelDecl * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TLabelDecl ();
   virtual TLabelDecl * conv_TLabelDecl ();
   virtual TLabelDecl * toTLabelDecl ();
};

class TLabelSect : public TDeclSect
{
public:
   Sequence < TLabelDecl * > items;

      TLabelDecl * first = nullptr;
      TLabelDecl * last = nullptr;
      void syncItems ();
      void link_item (TLabelDecl * item, TLabelDecl * bef, TLabelDecl * aft);
      void insertFirst (TLabelDecl * item);
      void add (TLabelDecl * item);
      void removeItem (TLabelDecl * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TLabelSect ();
   virtual TLabelSect * conv_TLabelSect ();
   virtual TLabelSect * toTLabelSect ();
};

class TConstDecl : public CmmBasic
{
public:
   string name;
   TType * typ;
   TExpr * val;

      TConstSect * up = nullptr;
      TConstDecl * prev = nullptr;
      TConstDecl * next = nullptr;
      void insertBefore (TConstDecl * item);
      void insertAfter (TConstDecl * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TConstDecl ();
   virtual TConstDecl * conv_TConstDecl ();
   virtual TConstDecl * toTConstDecl ();
};

class TConstSect : public TDeclSect
{
public:
   Sequence < TConstDecl * > items;

      TConstDecl * first = nullptr;
      TConstDecl * last = nullptr;
      void syncItems ();
      void link_item (TConstDecl * item, TConstDecl * bef, TConstDecl * aft);
      void insertFirst (TConstDecl * item);
      void add (TConstDecl * item);
      void removeItem (TConstDecl * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TConstSect ();
   virtual TConstSect * conv_TConstSect ();
   virtual TConstSect * toTConstSect ();
};

class TTypeDecl : public CmmBasic
{
public:
   string name;
   TType * typ;

      TTypeSect * up = nullptr;
      TTypeDecl * prev = nullptr;
      TTypeDecl * next = nullptr;
      void insertBefore (TTypeDecl * item);
      void insertAfter (TTypeDecl * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TTypeDecl ();
   virtual TTypeDecl * conv_TTypeDecl ();
   virtual TTypeDecl * toTTypeDecl ();
};

class TTypeSect : public TDeclSect
{
public:
   Sequence < TTypeDecl * > items;

      TTypeDecl * first = nullptr;
      TTypeDecl * last = nullptr;
      void syncItems ();
      void link_item (TTypeDecl * item, TTypeDecl * bef, TTypeDecl * aft);
      void insertFirst (TTypeDecl * item);
      void add (TTypeDecl * item);
      void removeItem (TTypeDecl * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TTypeSect ();
   virtual TTypeSect * conv_TTypeSect ();
   virtual TTypeSect * toTTypeSect ();
};

class TVarItem : public CmmBasic
{
public:
   string name;

      TVarDecl * up = nullptr;
      TVarItem * prev = nullptr;
      TVarItem * next = nullptr;
      void insertBefore (TVarItem * item);
      void insertAfter (TVarItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TVarItem ();
   virtual TVarItem * conv_TVarItem ();
   virtual TVarItem * toTVarItem ();
};

class TVarDecl : public CmmBasic
{
public:
   Sequence < TVarItem * > items;
   TType * typ;
   TExpr * ini;

      TVarItem * first = nullptr;
      TVarItem * last = nullptr;
      void syncItems ();
      void link_item (TVarItem * item, TVarItem * bef, TVarItem * aft);
      void insertFirst (TVarItem * item);
      void add (TVarItem * item);
      void removeItem (TVarItem * item);
      void removeAll ();

      TVarSect * up = nullptr;
      TVarDecl * prev = nullptr;
      TVarDecl * next = nullptr;
      void insertBefore (TVarDecl * item);
      void insertAfter (TVarDecl * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TVarDecl ();
   virtual TVarDecl * conv_TVarDecl ();
   virtual TVarDecl * toTVarDecl ();
};

class TVarSect : public TDeclSect
{
public:
   Sequence < TVarDecl * > items;

      TVarDecl * first = nullptr;
      TVarDecl * last = nullptr;
      void syncItems ();
      void link_item (TVarDecl * item, TVarDecl * bef, TVarDecl * aft);
      void insertFirst (TVarDecl * item);
      void add (TVarDecl * item);
      void removeItem (TVarDecl * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TVarSect ();
   virtual TVarSect * conv_TVarSect ();
   virtual TVarSect * toTVarSect ();
};

class TImportItem : public CmmBasic
{
public:
   string name;
   string path;

      TImportSect * up = nullptr;
      TImportItem * prev = nullptr;
      TImportItem * next = nullptr;
      void insertBefore (TImportItem * item);
      void insertAfter (TImportItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TImportItem ();
   virtual TImportItem * conv_TImportItem ();
   virtual TImportItem * toTImportItem ();
};

class TImportSect : public CmmBasic
{
public:
   Sequence < TImportItem * > items;

      TImportItem * first = nullptr;
      TImportItem * last = nullptr;
      void syncItems ();
      void link_item (TImportItem * item, TImportItem * bef, TImportItem * aft);
      void insertFirst (TImportItem * item);
      void add (TImportItem * item);
      void removeItem (TImportItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TImportSect ();
   virtual TImportSect * conv_TImportSect ();
   virtual TImportSect * toTImportSect ();
};

class TModule : public CmmBasic
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TModule ();
   virtual TModule * conv_TModule ();
   virtual TModule * toTModule ();
};

class TUnitModule : public TModule
{
public:
   string name;
   TImportSect * intf_imports;
   TDeclGroup * intf_decl;
   TImportSect * impl_imports;
   TDeclGroup * impl_decl;
   TStatSeq * init;
   TStatSeq * finish;
   bool no_begin;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TUnitModule ();
   virtual TUnitModule * conv_TUnitModule ();
   virtual TUnitModule * toTUnitModule ();
};

class TProgramModule : public TModule
{
public:
   string name;
   TImportSect * impl_imports;
   TDeclGroup * impl_decl;
   TStatSeq * init;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TProgramModule ();
   virtual TProgramModule * conv_TProgramModule ();
   virtual TProgramModule * toTProgramModule ();
};

class TLibraryModule : public TModule
{
public:
   string name;
   TImportSect * impl_imports;
   TDeclGroup * impl_decl;
   TStatSeq * init;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TLibraryModule ();
   virtual TLibraryModule * conv_TLibraryModule ();
   virtual TLibraryModule * toTLibraryModule ();
};

class TTermExpr : public TExpr
{
public:
   TExpr * left;
   TExpr * right;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TTermExpr ();
   virtual TTermExpr * conv_TTermExpr ();
   virtual TTermExpr * toTTermExpr ();
};

class TSimpleExpr : public TExpr
{
public:
   TExpr * left;
   TExpr * right;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TSimpleExpr ();
   virtual TSimpleExpr * conv_TSimpleExpr ();
   virtual TSimpleExpr * toTSimpleExpr ();
};

class TCompleteExpr : public TExpr
{
public:
   TExpr * left;
   TExpr * right;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   TCompleteExpr ();
   virtual TCompleteExpr * conv_TCompleteExpr ();
   virtual TCompleteExpr * toTCompleteExpr ();
};

class PropertyIfc
{
   public:
      virtual void add_bool (string name, bool value) {  }
      virtual void add_schar (string name, signed char value) {  }
      virtual void add_short (string name, short value) {  }
      virtual void add_int (string name, int value) {  }
      virtual void add_long_long (string name, long long value) {  }
      virtual void add_unsigned_char (string name, unsigned char value) {  }
      virtual void add_unsigned_short (string name, unsigned short value) {  }
      virtual void add_unsigned_int (string name, unsigned int value) {  }
      virtual void add_unsigned_long_long (string name, unsigned long long value) {  }
      virtual void add_string (string name, string value) {  }
      virtual void add_memory (string name, Memory value) {  }
      virtual void add_pointer (string name, CmmBasic * value) {  }
      virtual void add_unknown (string name) {  }

   public:
      PropertyIfc ();
};

class TreeIfc
{
   public:
      virtual void add (string name, CmmBasic * value) {  }

   public:
      TreeIfc ();
};

CLOSE_NAMESPACE

#endif //pas_data.hpp
