#include "ast_nodes.hh"

#include <sstream>

namespace twlm::ccpl::abstraction
{
std::string Type::to_string() const
{
    std::ostringstream out;
    switch (kind)
    {
        case TypeKind::BASIC:
            out << data_type_to_string(basic_type);
            break;
        case TypeKind::POINTER:
            out << base_type->to_string() << "*";
            break;
        case TypeKind::ARRAY:
            out << base_type->to_string() << "[" << array_size << "]";
            break;
        case TypeKind::FUNCTION:
            out << return_type->to_string() << "(";
            for (size_t idx = 0; idx < param_types.size(); ++idx)
            {
                if (idx > 0)
                    out << ", ";
                out << param_types[idx]->to_string();
            }
            out << ")";
            break;
        case TypeKind::STRUCT:
            out << "struct " << struct_name;
            break;
    }
    return out.str();
}

std::string BinaryOpExpr::to_string() const
{
    std::ostringstream out;
    out << "(" << left->to_string();
    switch (op)
    {
        case TAC_OP::ADD:
            out << " + ";
            break;
        case TAC_OP::SUB:
            out << " - ";
            break;
        case TAC_OP::MUL:
            out << " * ";
            break;
        case TAC_OP::DIV:
            out << " / ";
            break;
        case TAC_OP::EQ:
            out << " == ";
            break;
        case TAC_OP::NE:
            out << " != ";
            break;
        case TAC_OP::LT:
            out << " < ";
            break;
        case TAC_OP::LE:
            out << " <= ";
            break;
        case TAC_OP::GT:
            out << " > ";
            break;
        case TAC_OP::GE:
            out << " >= ";
            break;
        default:
            out << " ? ";
            break;
    }
    out << right->to_string() << ")";
    return out.str();
}

std::string UnaryOpExpr::to_string() const
{
    std::ostringstream out;
    switch (op)
    {
        case TAC_OP::NEG:
            out << "-";
            break;
        default:
            out << "?";
            break;
    }
    out << operand->to_string();
    return out.str();
}

std::string AssignExpr::to_string() const
{
    std::ostringstream out;
    // for some reason, parser may not properly recognize the priority of expressions.
    out << "(" << target->to_string() << " = " << value->to_string() << ")";
    return out.str();
}

std::string FuncCallExpr::to_string() const
{
    std::ostringstream out;
    out << func_name << "(";
    for (size_t idx = 0; idx < arguments.size(); ++idx)
    {
        if (idx > 0)
            out << ", ";
        out << arguments[idx]->to_string();
    }
    out << ")";
    return out.str();
}

std::string ArrayAccessExpr::to_string() const
{
    return array->to_string() + "[" + index->to_string() + "]";
}

bool ArrayAccessExpr::all_constant_access() const
{
    if (this->index->kind != ASTNodeKind::CONST_INT)
    {
        return false;
    }
    if (this->array->kind == ASTNodeKind::IDENTIFIER)
    {
        return true;
    }

    if (this->array->kind == ASTNodeKind::ARRAY_ACCESS)
    {
        const ArrayAccessExpr* cur_expr = dynamic_cast<const ArrayAccessExpr*>(this->array.get());
        return cur_expr->all_constant_access();
    }
    else if (this->array->kind == ASTNodeKind::MEMBER_ACCESS)
    {
        const MemberAccessExpr* cur_expr = dynamic_cast<const MemberAccessExpr*>(this->array.get());
        return cur_expr->all_constant_access();
    }
    return true;
}

std::string MemberAccessExpr::to_string() const
{
    return object->to_string() + (is_pointer_access ? "->" : ".") + member_name;
}

bool MemberAccessExpr::all_constant_access() const
{
    if (this->object->kind == ASTNodeKind::IDENTIFIER)
    {
        return true;
    }

    if (this->object->kind == ASTNodeKind::ARRAY_ACCESS)
    {
        const ArrayAccessExpr* cur_expr = dynamic_cast<const ArrayAccessExpr*>(this->object.get());
        return cur_expr->all_constant_access();
    }
    else if (this->object->kind == ASTNodeKind::MEMBER_ACCESS)
    {
        const MemberAccessExpr* cur_expr = dynamic_cast<const MemberAccessExpr*>(this->object.get());
        return cur_expr->all_constant_access();
    }
    return true;
}

std::string AddressOfExpr::to_string() const
{
    return "&" + operand->to_string();
}

std::string DereferenceExpr::to_string() const
{
    return "*" + operand->to_string();
}

std::string ExprStmt::to_string() const
{
    if (expression)
    {
        return expression->to_string() + ";";
    }
    return ";";
}

std::string BlockStmt::to_string() const
{
    std::ostringstream out;
    out << "{\n";
    for (const auto& stmt : statements)
    {
        out << "  " << stmt->to_string() << "\n";
    }
    out << "}";
    return out.str();
}

std::string IfStmt::to_string() const
{
    std::ostringstream out;
    out << "if (" << condition->to_string() << ") " << then_branch->to_string();
    if (else_branch)
    {
        out << " else " << else_branch->to_string();
    }
    return out.str();
}

std::string WhileStmt::to_string() const
{
    return "while (" + condition->to_string() + ") " + body->to_string();
}

std::string ForStmt::to_string() const
{
    std::ostringstream out;
    out << "for (";
    if (init)
        out << init->to_string();
    out << "; ";
    if (condition)
        out << condition->to_string();
    out << "; ";
    if (update)
        out << update->to_string();
    out << ") " << body->to_string();
    return out.str();
}

std::string ReturnStmt::to_string() const
{
    if (return_value)
    {
        return "return " + return_value->to_string() + ";";
    }
    return "return;";
}

std::string InputStmt::to_string() const
{
    return "input " + var_name + ";";
}

std::string OutputStmt::to_string() const
{
    return "output " + expression->to_string() + ";";
}

std::string SwitchStmt::to_string() const
{
    return "switch (" + condition->to_string() + ") " + body->to_string();
}

std::string CaseStmt::to_string() const
{
    return "case " + std::to_string(value) + ":";
}

std::string VarDecl::to_string() const
{
    std::ostringstream out;
    out << var_type->to_string() << " " << name;
    if (init_value)
    {
        out << " = " << init_value->to_string();
    }
    out << ";";
    return out.str();
}

std::string ParamDecl::to_string() const
{
    return param_type->to_string() + " " + name;
}

std::string FuncDecl::to_string() const
{
    std::ostringstream out;
    out << return_type->to_string() << " " << name << "(";
    for (size_t idx = 0; idx < parameters.size(); ++idx)
    {
        if (idx > 0)
            out << ", ";
        out << parameters[idx]->to_string();
    }
    out << ")";
    if (body)
    {
        out << " " << body->to_string();
    }
    else
    {
        out << ";";
    }
    return out.str();
}

std::string StructDecl::to_string() const
{
    std::ostringstream out;
    out << "struct " << name << " {\n";
    for (const auto& field : fields)
    {
        out << "  " << field->to_string() << "\n";
    }
    out << "};";
    return out.str();
}

std::string Program::to_string() const
{
    std::ostringstream out;
    for (const auto& decl : declarations)
    {
        out << decl->to_string() << "\n\n";
    }
    return out.str();
}

} // namespace twlm::ccpl::abstraction