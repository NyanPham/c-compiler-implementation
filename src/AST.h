#ifndef AST_H
#define AST_H

#include <string>
#include <memory>
#include <optional>
#include <vector>
#include <map>

#include "Types.h"
#include "Const.h"

/*
program = Program(declaration*)
declaration = FunDecl(function_declaration)
    | VarDecl(variable_declaration)
    | TypeDecl(struct_or_union_declaration)
variable_declaration = (identifier name, initializer? init, type var_type, storage_class?)
function_declaration = (identifier name, identifier* params, block? body, type fun_type, storage_class?)
which = Struct | Union
struct_or_union_declaration = (struct_or_union: which, string tag, member_declaration* members)
member_declaration = (identifier member_name, type member_type)
initializer = SingleInit(exp) | CompoundInit(initializer* list)
type = Char | SChar | UChar | Int | Long | UInt | ULong | Double | Void
    | FunType(type* params, type ret)
    | Array(type elem_type, int size)
    | PointerType(type referenced)
    | Structure(identifier tag)
    | Union(identifier tag)
storage_class = Static | Extern
block = Block(block_item*)
block_item = S(Statement) | D(Declaration)
for_init = InitDecl(variable_declaration) | InitExp(exp?)
statement = Return(exp?)
    | Expression(exp)
    | If(exp condition, statement then, statement? else)
    | Compound(block)
    | Break
    | Continue
    | While(exp condition, statement body, identifier id)
    | DoWhile(statement body, exp condition, identifier id)
    | For(for_init init, exp? condition, exp? post, statement body, identifier id)
    | Switch(exp control, statement body, Map<int?, identifier> cases, identifier id)
    | Case(exp, statement body, identifier id)
    | Default(statement body, identifier id)
    | Null
    | LabeledStatement(indentifier label, statement)
    | Goto(identifier label)
exp = Constant(const, type)
    | String(string)
    | Var(identifier, type)
    | Unary(unary_operator, exp, type)
    | Binary(binary_operator, exp, exp, type)
    | Assignment(exp, exp, type)
    | CompoundAssignment(binary_operator, exp, exp, type)
    | PostfixIncr(exp, type)
    | PostfixDecr(exp, type)
    | Conditional(exp condition, exp then, exp else, type)
    | FunctionCall(identifier, exp* args, type)
    | Dereference(exp)
    | AddrOf(exp)
    | Subscript(exp, exp, type)
    | SizeOf(exp, type)
    | SizeOfT(type, type)
    | Dot(exp strct_or_union, string member, type)
    | Arrow(exp strct_or_union, string member, type)
unary_operator = Complement | Negate | Not | Incr | Decr
binary_operator = Add | Subtract | Multiply | Divide | Remainder | And | Or
    | Equal | NotEqual | LessThan | LessOrEqual
    | GreaterThan | GreaterOrEqual
    | BitwiseAnd | BitwiseXor | BitwiseOr | BitShiftLeft | BitShiftRight
const = ConstInt(int) | ConstLong(int) | ConstUInt(int) | ConstULong(int) | ConstDouble(double)
    | ConstChar(int) | ConstUChar(int)
*/

namespace AST
{
    class Node;
    class Constant;
    class String;
    class Cast;
    class Var;
    class Assignment;
    class CompoundAssignment;
    class PostfixIncr;
    class PostfixDecr;
    class Conditional;
    class Binary;
    class Unary;
    class Return;
    class ExpressionStmt;
    class If;
    class Compound;
    class Break;
    class Continue;
    class While;
    class DoWhile;
    class For;
    class Switch;
    class Case;
    class Default;
    class Null;
    class LabeledStatement;
    class Goto;
    class FunctionCall;
    class Dereference;
    class AddrOf;
    class Subscript;
    class SizeOfT;
    class SizeOf;
    class Dot;
    class Arrow;
    class ForInit;
    class InitDecl;
    class InitExp;
    class Expression;
    class Statement;
    class Declaration;
    class SingleInit;
    class CompoundInit;
    class Initializer;
    class FunctionDeclaration;
    class VariableDeclaration;
    class TypeDeclaration;
    class MemberDeclaration;
    class BlockItem;
    class Program;

    enum class NodeType
    {
        Program,
        VariableDeclaration,
        FunctionDeclaration,
        TypeDeclaration,
        MemberDeclaration,
        SingleInit,
        CompoundInit,
        Return,
        ExpressionStmt,
        If,
        Compound,
        Break,
        Continue,
        While,
        DoWhile,
        For,
        Switch,
        Case,
        Default,
        Null,
        LabeledStatement,
        Goto,
        Constant,
        String,
        Cast,
        Unary,
        Binary,
        Var,
        Assignment,
        CompoundAssignment,
        PostfixIncr,
        PostfixDecr,
        Conditional,
        FunctionCall,
        Dereference,
        AddrOf,
        Subscript,
        SizeOfT,
        SizeOf,
        Dot,
        Arrow,
        InitDecl,
        InitExp,
    };

    enum class UnaryOp
    {
        Complement,
        Negate,
        Not,
        Incr,
        Decr,
    };

    enum class BinaryOp
    {
        Add,
        Subtract,
        Multiply,
        Divide,
        Remainder,
        And,
        Or,
        Equal,
        NotEqual,
        LessThan,
        LessOrEqual,
        GreaterThan,
        GreaterOrEqual,
        BitwiseAnd,
        BitwiseOr,
        BitwiseXor,
        BitShiftLeft,
        BitShiftRight,
    };

    enum class StorageClass
    {
        Static,
        Extern,
    };

    enum class Which
    {
        Struct,
        Union,
    };

    using Block = std::vector<BlockItem *>;

    struct CaseMapComparator
    {
        bool operator()(const std::shared_ptr<Constants::Const> &lhs,
                        const std::shared_ptr<Constants::Const> &rhs) const
        {
            if (!lhs && !rhs)
                return false;
            if (!lhs)
                return true;
            if (!rhs)
                return false;

            const auto &lhsVal = *lhs;
            const auto &rhsVal = *rhs;

            if (Constants::isConstInt(lhsVal) && Constants::isConstInt(rhsVal))
            {
                return Constants::getConstInt(lhsVal)->val < Constants::getConstInt(rhsVal)->val;
            }
            else if (Constants::isConstLong(lhsVal) && Constants::isConstLong(rhsVal))
            {
                return Constants::getConstLong(lhsVal)->val < Constants::getConstLong(rhsVal)->val;
            }
            else if (Constants::isConstUInt(lhsVal) && Constants::isConstUInt(rhsVal))
            {
                return Constants::getConstUInt(lhsVal)->val < Constants::getConstUInt(rhsVal)->val;
            }
            else if (Constants::isConstULong(lhsVal) && Constants::isConstULong(rhsVal))
            {
                return Constants::getConstULong(lhsVal)->val < Constants::getConstULong(rhsVal)->val;
            }
            else
            {
                return Constants::isConstInt(lhsVal);
            }
        }
    };

    using CaseMap = std::map<std::shared_ptr<Constants::Const>, std::string, CaseMapComparator>;

    class Node
    {
    public:
        Node(NodeType type) : _type{type} {}
        NodeType getType() const { return _type; }
        virtual ~Node() = default;

    private:
        NodeType _type;
    };

    class Expression : public Node
    {
    public:
        Expression(NodeType type, std::optional<Types::DataType> dataType = std::nullopt) : Node(type), _dataType{dataType} {}
        virtual ~Expression() = default;

        const std::optional<Types::DataType> &getDataType() const { return _dataType; }
        void setDataType(const std::optional<Types::DataType> &dataType) { _dataType = dataType; }

    private:
        std::optional<Types::DataType> _dataType = std::nullopt;
    };

    class ForInit : public Node
    {
    public:
        ForInit(NodeType type) : Node(type) {}
        virtual ~ForInit() = default;
    };

    class BlockItem : public Node
    {
    public:
        BlockItem(NodeType type) : Node(type) {}
        virtual ~BlockItem() = default;
    };

    class Statement : public BlockItem
    {
    public:
        Statement(NodeType type) : BlockItem(type) {}
        virtual ~Statement() = default;
    };

    class Initializer : public Node
    {
    public:
        Initializer(NodeType type, std::optional<Types::DataType> dataType = std::nullopt) : Node(type), _dataType{dataType} {}
        virtual ~Initializer() = default;

        const std::optional<Types::DataType> &getDataType() const { return _dataType; }
        void setDataType(const std::optional<Types::DataType> &dataType) { _dataType = dataType; }

    private:
        std::optional<Types::DataType> _dataType = std::nullopt;
    };

    class SingleInit : public Initializer
    {
    public:
        SingleInit(Expression *exp) : Initializer(NodeType::SingleInit), _exp{exp} {}

        Expression *getExp() const { return _exp; }

    private:
        Expression *_exp;
    };

    class CompoundInit : public Initializer
    {
    public:
        CompoundInit(std::vector<Initializer *> inits) : Initializer(NodeType::CompoundInit), _inits{std::move(inits)} {}

        const std::vector<Initializer *> &getInits() const { return _inits; }

    private:
        std::vector<Initializer *> _inits;
    };

    class Declaration : public BlockItem
    {
    public:
        Declaration(NodeType type) : BlockItem(type) {}
        virtual ~Declaration() = default;
    };

    class VariableDeclaration : public Declaration
    {
    public:
        VariableDeclaration(const std::string &name, Initializer *init, const Types::DataType &varType, std::optional<StorageClass> storageClass = std::nullopt)
            : Declaration(NodeType::VariableDeclaration), _name{name}, _init{init}, _varType{varType}, _storageClass{storageClass}
        {
        }

        const std::string &getName() const { return _name; }
        Initializer *getInit() const { return _init; }
        const Types::DataType &getVarType() const { return _varType; }
        const std::optional<StorageClass> &getOptStorageClass() const { return _storageClass; }

    private:
        std::string _name;
        Initializer *_init;
        Types::DataType _varType;
        std::optional<StorageClass> _storageClass;
    };

    class TypeDeclaration : public Declaration
    {
    public:
        TypeDeclaration(Which structOrUnion, const std::string &tag, std::vector<MemberDeclaration *> members)
            : Declaration(NodeType::TypeDeclaration), _structOrUnion{structOrUnion}, _tag{tag}, _members{std::move(members)}
        {
        }

        Which getStructOrUnion() const { return _structOrUnion; }
        const std::string &getTag() const { return _tag; }
        const std::vector<MemberDeclaration *> &getMembers() const { return _members; }

    private:
        Which _structOrUnion;
        std::string _tag;
        std::vector<MemberDeclaration *> _members;
    };

    class MemberDeclaration : public Declaration
    {
    public:
        MemberDeclaration(const std::string &memberName, const std::shared_ptr<Types::DataType> &memberType)
            : Declaration(NodeType::MemberDeclaration), _memberName(memberName), _memberType(memberType)
        {
        }

        const std::string &getMemberName() const { return _memberName; }
        const std::shared_ptr<Types::DataType> &getMemberType() const { return _memberType; }

    private:
        std::string _memberName;
        std::shared_ptr<Types::DataType> _memberType;
    };

    class Constant : public Expression
    {
    public:
        Constant(std::shared_ptr<Constants::Const> c, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Constant, dataType), _c{std::move(c)} {}

        const std::shared_ptr<Constants::Const> &getConst() const { return _c; }

    private:
        std::shared_ptr<Constants::Const> _c;
    };

    class String : public Expression
    {
    public:
        String(const std::string &str, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::String, dataType), _str{str} {}

        const std::string &getStr() const { return _str; }

    private:
        std::string _str;
    };

    class Cast : public Expression
    {
    public:
        Cast(Types::DataType targetType, Expression *exp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Cast, dataType), _targetType{std::move(targetType)}, _exp{exp} {}

        const Types::DataType &getTargetType() const { return _targetType; }
        Expression *getExp() const { return _exp; }

    private:
        Types::DataType _targetType;
        Expression *_exp;
    };

    class Binary : public Expression
    {
    public:
        Binary(BinaryOp op, Expression *exp1, Expression *exp2, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Binary, dataType), _op{op}, _exp1{exp1}, _exp2{exp2} {}

        BinaryOp getOp() const { return _op; }
        Expression *getExp1() const { return _exp1; }
        Expression *getExp2() const { return _exp2; }

    private:
        BinaryOp _op;
        Expression *_exp1;
        Expression *_exp2;
    };

    class Unary : public Expression
    {
    public:
        Unary(UnaryOp op, Expression *exp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Unary, dataType), _op{op}, _exp{exp} {}

        UnaryOp getOp() const { return _op; }
        Expression *getExp() const { return _exp; }

    private:
        UnaryOp _op;
        Expression *_exp;
    };

    class Var : public Expression
    {
    public:
        Var(const std::string &name, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Var, dataType), _name{name} {}

        const std::string &getName() const { return _name; }

    private:
        std::string _name;
    };

    class Assignment : public Expression
    {
    public:
        Assignment(Expression *left, Expression *right, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Assignment, dataType), _left{left}, _right{right} {}

        Expression *getLeftExp() const { return _left; }
        Expression *getRightExp() const { return _right; }

    private:
        Expression *_left;
        Expression *_right;
    };

    class CompoundAssignment : public Expression
    {
    public:
        CompoundAssignment(BinaryOp op, Expression *left, Expression *right, std::optional<Types::DataType> resultType = std::nullopt, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::CompoundAssignment, dataType), _op{op}, _left{left}, _right{right}, _resultType{std::move(resultType)} {}

        BinaryOp getOp() const { return _op; }
        Expression *getLeftExp() const { return _left; }
        Expression *getRightExp() const { return _right; }
        const std::optional<Types::DataType> &getResultType() const { return _resultType; }

    private:
        BinaryOp _op;
        Expression *_left;
        Expression *_right;
        std::optional<Types::DataType> _resultType;
    };

    class PostfixIncr : public Expression
    {
    public:
        PostfixIncr(Expression *exp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::PostfixIncr, dataType), _exp{exp} {}

        Expression *getExp() const { return _exp; }

    private:
        Expression *_exp;
    };

    class PostfixDecr : public Expression
    {
    public:
        PostfixDecr(Expression *exp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::PostfixDecr, dataType), _exp{exp} {}

        Expression *getExp() const { return _exp; }

    private:
        Expression *_exp;
    };

    class Conditional : public Expression
    {
    public:
        Conditional(Expression *condition, Expression *then, Expression *elseExp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Conditional, dataType), _condition{condition}, _then{then}, _else{elseExp} {}

        Expression *getCondition() const { return _condition; }
        Expression *getThen() const { return _then; }
        Expression *getElse() const { return _else; }

    private:
        Expression *_condition;
        Expression *_then;
        Expression *_else;
    };

    class FunctionCall : public Expression
    {
    public:
        FunctionCall(const std::string &fnName, std::vector<Expression *> args, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::FunctionCall, dataType), _fnName{fnName}, _args{std::move(args)} {}

        const std::string &getName() const { return _fnName; }
        const std::vector<Expression *> &getArgs() const { return _args; }

    private:
        std::string _fnName;
        std::vector<Expression *> _args;
    };

    class Dereference : public Expression
    {
    public:
        Dereference(Expression *exp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Dereference, dataType), _innerExp{exp} {}

        Expression *getInnerExp() const { return _innerExp; }

    private:
        Expression *_innerExp;
    };

    class AddrOf : public Expression
    {
    public:
        AddrOf(Expression *exp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::AddrOf, dataType), _innerExp{exp} {}

        Expression *getInnerExp() const { return _innerExp; }

    private:
        Expression *_innerExp;
    };

    class Subscript : public Expression
    {
    public:
        Subscript(Expression *exp1, Expression *exp2, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Subscript, dataType), _exp1{exp1}, _exp2{exp2} {}

        Expression *getExp1() const { return _exp1; }
        Expression *getExp2() const { return _exp2; }

    private:
        Expression *_exp1;
        Expression *_exp2;
    };

    class SizeOfT : public Expression
    {
    public:
        SizeOfT(std::shared_ptr<Types::DataType> typeName, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::SizeOfT, dataType), _typeName{std::move(typeName)} {}

        const std::shared_ptr<Types::DataType> &getTypeName() const { return _typeName; }

    private:
        std::shared_ptr<Types::DataType> _typeName;
    };

    class SizeOf : public Expression
    {
    public:
        SizeOf(Expression *innerExp, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::SizeOf, dataType), _innerExp{innerExp} {}

        Expression *getInnerExp() const { return _innerExp; }

    private:
        Expression *_innerExp;
    };

    class Dot : public Expression
    {
    public:
        Dot(Expression *strctOrUnion, const std::string &member, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Dot, dataType), _strctOrUnion{strctOrUnion}, _member{member}
        {
        }

        Expression *getStructOrUnion() const { return _strctOrUnion; }
        const std::string &getMember() const { return _member; }

    private:
        Expression *_strctOrUnion;
        std::string _member;
    };

    class Arrow : public Expression
    {
    public:
        Arrow(Expression *strctOrUnion, const std::string &member, std::optional<Types::DataType> dataType = std::nullopt)
            : Expression(NodeType::Arrow, dataType), _strctOrUnion{strctOrUnion}, _member{member}
        {
        }

        Expression *getStructOrUnion() const { return _strctOrUnion; }
        const std::string &getMember() const { return _member; }

    private:
        Expression *_strctOrUnion;
        std::string _member;
    };

    class Return : public Statement
    {
    public:
        Return(Expression *value = nullptr)
            : Statement(NodeType::Return), _value{value} {}

        Expression *getValue() const { return _value; }

    private:
        Expression *_value;
    };

    class ExpressionStmt : public Statement
    {
    public:
        ExpressionStmt(Expression *exp)
            : Statement(NodeType::ExpressionStmt), _exp{exp} {}

        Expression *getExp() const { return _exp; }

    private:
        Expression *_exp;
    };

    class If : public Statement
    {
    public:
        If(Expression *condition, Statement *thenClause, Statement *elseClause = nullptr)
            : Statement(NodeType::If), _condition{condition}, _thenClause{thenClause}, _elseClause{elseClause} {}

        Expression *getCondition() const { return _condition; }
        Statement *getThenClause() const { return _thenClause; }
        Statement *getElseClause() const { return _elseClause; }

    private:
        Expression *_condition;
        Statement *_thenClause;
        Statement *_elseClause;
    };

    class Compound : public Statement
    {
    public:
        Compound(const Block &block) : Statement(NodeType::Compound), _block{block} {}

        const Block &getBlock() const { return _block; }

    private:
        Block _block;
    };

    class Break : public Statement
    {
    public:
        Break(const std::string &id)
            : Statement(NodeType::Break), _id{id} {}

        const std::string &getId() const { return _id; }

    private:
        std::string _id;
    };

    class Continue : public Statement
    {
    public:
        Continue(const std::string &id)
            : Statement(NodeType::Continue), _id{id} {}

        const std::string &getId() const { return _id; }

    private:
        std::string _id;
    };

    class While : public Statement
    {
    public:
        While(Expression *condition, Statement *body, const std::string &id)
            : Statement(NodeType::While), _condition{condition}, _body{body}, _id{id} {}

        Expression *getCondition() const { return _condition; }
        Statement *getBody() const { return _body; }
        const std::string &getId() const { return _id; }

    private:
        Expression *_condition;
        Statement *_body;
        std::string _id;
    };

    class DoWhile : public Statement
    {
    public:
        DoWhile(Statement *body, Expression *condition, const std::string &id)
            : Statement(NodeType::DoWhile), _body{body}, _condition{condition}, _id{id} {}

        Statement *getBody() const { return _body; }
        Expression *getCondition() const { return _condition; }
        const std::string &getId() const { return _id; }

    private:
        Statement *_body;
        Expression *_condition;
        std::string _id;
    };

    class For : public Statement
    {
    public:
        For(ForInit *init,
            Expression *condition,
            Expression *post,
            Statement *body,
            std::string id)
            : Statement(NodeType::For), _init{init}, _condition{condition}, _post{post}, _body{body}, _id{std::move(id)}
        {
        }

        bool hasCondition() const { return _condition != nullptr; }
        bool hasPost() const { return _post != nullptr; }

        ForInit *getInit() const { return _init; }
        Expression *getCondition() const { return _condition; }
        Expression *getPost() const { return _post; }
        Statement *getBody() const { return _body; }
        const std::string &getId() const { return _id; }

    private:
        ForInit *_init;
        Expression *_condition;
        Expression *_post;
        Statement *_body;
        std::string _id;
    };

    class Switch : public Statement
    {
    public:
        Switch(
            Expression *control,
            Statement *body,
            std::optional<CaseMap> cases,
            std::string id)
            : Statement(NodeType::Switch), _control{control}, _body{body}, _cases{std::move(cases)}, _id{std::move(id)} {}

        Expression *getControl() const { return _control; }
        Statement *getBody() const { return _body; }
        const std::optional<CaseMap> &getOptCases() const { return _cases; }
        const std::string &getId() const { return _id; }

    private:
        Expression *_control;
        Statement *_body;
        std::optional<CaseMap> _cases;
        std::string _id;
    };

    class Case : public Statement
    {
    public:
        Case(
            Expression *value,
            Statement *body,
            std::string id)
            : Statement(NodeType::Case), _value{value}, _body{body}, _id{std::move(id)}
        {
        }

        Expression *getValue() const { return _value; }
        Statement *getBody() const { return _body; }
        const std::string &getId() const { return _id; }

    private:
        Expression *_value;
        Statement *_body;
        std::string _id;
    };

    class Default : public Statement
    {
    public:
        Default(
            Statement *body,
            std::string id)
            : Statement(NodeType::Default), _body{body}, _id{std::move(id)}
        {
        }

        Statement *getBody() const { return _body; }
        const std::string &getId() const { return _id; }

    private:
        Statement *_body;
        std::string _id;
    };

    class Null : public Statement
    {
    public:
        Null() : Statement(NodeType::Null) {}
    };

    class LabeledStatement : public Statement
    {
    public:
        LabeledStatement(const std::string &label, Statement *statement)
            : Statement(NodeType::LabeledStatement), _label{label}, _statement{statement}
        {
        }
        const std::string &getLabel() const { return _label; }
        Statement *getStatement() const { return _statement; }

    private:
        std::string _label;
        Statement *_statement;
    };

    class Goto : public Statement
    {
    public:
        Goto(const std::string &label)
            : Statement(NodeType::Goto), _label{label}
        {
        }

        const std::string &getLabel() const { return _label; }

    private:
        std::string _label;
    };

    class InitDecl : public ForInit
    {
    public:
        InitDecl(VariableDeclaration *decl)
            : ForInit(NodeType::InitDecl), _decl{decl}
        {
        }

        VariableDeclaration *getDecl() const { return _decl; }

    private:
        VariableDeclaration *_decl;
    };

    class InitExp : public ForInit
    {
    public:
        InitExp(Expression *exp = nullptr)
            : ForInit(NodeType::InitExp), _exp{exp}
        {
        }

        Expression *getExp() const { return _exp; }

    private:
        Expression *_exp;
    };

    class FunctionDeclaration : public Declaration
    {
    public:
        FunctionDeclaration(const std::string &name, std::vector<std::string> params, Block *body, const Types::DataType &funType, std::optional<StorageClass> storageClass = std::nullopt)
            : Declaration(NodeType::FunctionDeclaration), _name{name}, _params{std::move(params)}, _body{body}, _funType{funType}, _storageClass{storageClass} {}

        const std::string &getName() const { return _name; }
        const std::vector<std::string> &getParams() const { return _params; }
        Block *getBody() const { return _body; }
        const Types::DataType &getFunType() const { return _funType; }
        const std::optional<StorageClass> &getOptStorageClass() const { return _storageClass; }

    private:
        std::string _name;
        std::vector<std::string> _params;
        Block *_body;
        Types::DataType _funType;
        std::optional<StorageClass> _storageClass;
    };

    class Program : public Node
    {
    public:
        Program(std::vector<Declaration *> decls)
            : Node(NodeType::Program), decls{std::move(decls)} {}

        const std::vector<Declaration *> &getDeclarations() const { return decls; }

    private:
        std::vector<Declaration *> decls;
    };
}

#endif