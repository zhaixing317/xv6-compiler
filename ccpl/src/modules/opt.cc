#include "opt.hh"

#include <iomanip>
#include <unordered_map>
#include <unordered_set>
using namespace twlm::ccpl::modules;

void TACOptimizer::warning(const std::string& module, const std::string& msg) const
{
    std::cerr << "AST Opt[" << module << "] Warning: " << msg << std::endl;
}

bool TACOptimizer::get_const_value(std::shared_ptr<SYM> sym, int& value) const
{
    if (!sym)
        return false;
    if (sym->type == SYM_TYPE::CONST_INT && sym->data_type == DATA_TYPE::INT)
    {
        value = std::get<int>(sym->value);
        return true;
    }
    else if (sym->type == SYM_TYPE::CONST_CHAR && sym->data_type == DATA_TYPE::CHAR)
    {
        value = std::get<char>(sym->value);
        return true;
    }
    return false;
}

std::shared_ptr<SYM> TACOptimizer::make_const(int value) const
{
    auto const_sym = std::make_shared<SYM>();
    const_sym->type = SYM_TYPE::CONST_INT;
    const_sym->value = value;
    const_sym->data_type = DATA_TYPE::INT;
    return const_sym;
}

bool TACOptimizer::constant_folding(std::shared_ptr<TAC> tac)
{
    bool changed = false;
    auto cur_tac = tac;

    while (cur_tac != nullptr)
    {
        // 二元运算
        if (cur_tac->op == TAC_OP::ADD || cur_tac->op == TAC_OP::SUB ||
            cur_tac->op == TAC_OP::MUL || cur_tac->op == TAC_OP::DIV)
        {
            int val_b, val_c;
            if (get_const_value(cur_tac->b, val_b) && get_const_value(cur_tac->c, val_c))
            {
                int result = 0;
                bool valid = true;

                switch (cur_tac->op)
                {
                    case TAC_OP::ADD:
                        result = val_b + val_c;
                        break;
                    case TAC_OP::SUB:
                        result = val_b - val_c;
                        break;
                    case TAC_OP::MUL:
                        result = val_b * val_c;
                        break;
                    case TAC_OP::DIV:
                        if (val_c != 0)
                        {
                            result = val_b / val_c;
                        }
                        else
                        {
                            valid = false; // 除零错误，丢给虚拟机玩吧
                            warning("Constant Folding", "Division by zero!!!");
                        }
                        break;
                    default:
                        valid = false;
                        break;
                }

                if (valid)
                {
                    // 转换为赋值指令
                    cur_tac->op = TAC_OP::COPY;
                    cur_tac->b = make_const(result);
                    cur_tac->c = nullptr;
                    changed = true;
                }
            }
        }
        // 比较运算
        else if (cur_tac->op == TAC_OP::EQ || cur_tac->op == TAC_OP::NE ||
                 cur_tac->op == TAC_OP::LT || cur_tac->op == TAC_OP::LE ||
                 cur_tac->op == TAC_OP::GT || cur_tac->op == TAC_OP::GE)
        {
            int val_b, val_c;
            if (get_const_value(cur_tac->b, val_b) && get_const_value(cur_tac->c, val_c))
            {
                int result = 0;

                switch (cur_tac->op)
                {
                    case TAC_OP::EQ:
                        result = (val_b == val_c) ? 1 : 0;
                        break;
                    case TAC_OP::NE:
                        result = (val_b != val_c) ? 1 : 0;
                        break;
                    case TAC_OP::LT:
                        result = (val_b < val_c) ? 1 : 0;
                        break;
                    case TAC_OP::LE:
                        result = (val_b <= val_c) ? 1 : 0;
                        break;
                    case TAC_OP::GT:
                        result = (val_b > val_c) ? 1 : 0;
                        break;
                    case TAC_OP::GE:
                        result = (val_b >= val_c) ? 1 : 0;
                        break;
                    default:
                        break;
                }

                cur_tac->op = TAC_OP::COPY;
                cur_tac->b = make_const(result);
                cur_tac->c = nullptr;
                changed = true;
            }
        }
        // 处理一元运算（NEG）
        else if (cur_tac->op == TAC_OP::NEG)
        {
            int val_b;
            if (get_const_value(cur_tac->b, val_b))
            {
                cur_tac->op = TAC_OP::COPY;
                cur_tac->b = make_const(-val_b);
                cur_tac->c = nullptr;
                changed = true;
            }
        }

        cur_tac = cur_tac->next;
    }

    return changed;
}

bool TACOptimizer::constant_propagation(std::shared_ptr<TAC> tac)
{
    bool changed = false;
    std::unordered_map<std::shared_ptr<SYM>, int> const_map;

    auto cur_tac = tac;
    while (cur_tac != nullptr)
    {
        // 先替换使用处的变量为常量
        // 但是对于指针操作（ADDR, LOAD_PTR, STORE_PTR），不能进行常量传播
        bool is_pointer_op = (cur_tac->op == TAC_OP::ADDR || cur_tac->op == TAC_OP::LOAD_PTR ||
                      cur_tac->op == TAC_OP::STORE_PTR);

        // 替换 b 操作数（但不替换ADDR的操作数）
        if (cur_tac->b && cur_tac->b->type == SYM_TYPE::VAR && !is_pointer_op)
        {
            auto found = const_map.find(cur_tac->b);
            if (found != const_map.end())
            {
                cur_tac->b = make_const(found->second);
                changed = true;
            }
        }

        // 替换 c 操作数
        if (cur_tac->c && cur_tac->c->type == SYM_TYPE::VAR && !is_pointer_op)
        {
            auto found = const_map.find(cur_tac->c);
            if (found != const_map.end())
            {
                cur_tac->c = make_const(found->second);
                changed = true;
            }
        }

        // 对于 RETURN、OUTPUT、ACTUAL 等指令，替换 a 操作数
        // 注意：出于安全性考虑，我们刻意不对 IFZ 的 a 操作数做常量传播，
        // 因为把循环或分支条件替换为常量会很容易在存在循环时改变语义。
        if (cur_tac->op == TAC_OP::RETURN || cur_tac->op == TAC_OP::OUTPUT ||
            cur_tac->op == TAC_OP::ACTUAL)
        {
            if (cur_tac->a && cur_tac->a->type == SYM_TYPE::VAR)
            {
                auto found = const_map.find(cur_tac->a);
                if (found != const_map.end())
                {
                    cur_tac->a = make_const(found->second);
                    changed = true;
                }
            }
        }

        // 如果是 COPY CONST，记录左值为常量
        if (cur_tac->op == TAC_OP::COPY && cur_tac->a && cur_tac->b)
        {
            int val;
            if (get_const_value(cur_tac->b, val))
            {
                if (cur_tac->a->type == SYM_TYPE::VAR)
                {
                    if (!cur_tac->a->name.empty() && cur_tac->a->name[0] == '@')
                    {
                        const_map[cur_tac->a] = val;
                    }
                }
            }
            else
            {
                // 如果赋值的右值不是常量，移除左值的常量信息
                const_map.erase(cur_tac->a);
            }
        }
        // 如果变量被重新赋值（作为目标），清除其常量信息
        else if (cur_tac->a && (cur_tac->op == TAC_OP::ADD || cur_tac->op == TAC_OP::SUB ||
                                cur_tac->op == TAC_OP::MUL || cur_tac->op == TAC_OP::DIV ||
                                cur_tac->op == TAC_OP::NEG || cur_tac->op == TAC_OP::EQ ||
                                cur_tac->op == TAC_OP::NE || cur_tac->op == TAC_OP::LT ||
                                cur_tac->op == TAC_OP::LE || cur_tac->op == TAC_OP::GT ||
                                cur_tac->op == TAC_OP::GE || cur_tac->op == TAC_OP::CALL ||
                                cur_tac->op == TAC_OP::INPUT || cur_tac->op == TAC_OP::STORE_PTR ||
                                cur_tac->op == TAC_OP::LOAD_PTR))
        {
            const_map.erase(cur_tac->a);
        }
        // 对于 STORE_PTR，清除被存储变量的常量信息
        else if (cur_tac->a && cur_tac->b && cur_tac->op == TAC_OP::ADDR)
        {
            const_map.erase(cur_tac->b);
        }

        cur_tac = cur_tac->next;
    }

    return changed;
}

bool TACOptimizer::copy_propagation(std::shared_ptr<TAC> tac)
{
    bool changed = false;

    // 建立变量到变量的映射表
    std::unordered_map<std::shared_ptr<SYM>, std::shared_ptr<SYM>> copy_map;

    auto cur_tac = tac;
    while (cur_tac != nullptr)
    {
        // 处理简单的拷贝赋值 a = b（b不是常量）
        // Only record copies when the LHS is a temporary to avoid
        // propagating user-level variable names across control-flow.
        if (cur_tac->op == TAC_OP::COPY && cur_tac->a && cur_tac->b &&
            cur_tac->b->type == SYM_TYPE::VAR)
        {
            if (!cur_tac->a->name.empty() && cur_tac->a->name[0] == '@')
            {
                copy_map[cur_tac->a] = cur_tac->b;
            }
            else
            {
                // if LHS is not a temp, ensure it doesn't retain stale mapping
                copy_map.erase(cur_tac->a);
            }
        }
        // 如果变量被重新赋值，清除其拷贝信息
        else if (cur_tac->a)
        {
            copy_map.erase(cur_tac->a);
        }

        // 替换使用处
        // 但是对于指针操作（ADDR, LOAD_PTR, STORE_PTR），不能进行拷贝传播
        bool is_pointer_op = (cur_tac->op == TAC_OP::ADDR || cur_tac->op == TAC_OP::LOAD_PTR ||
                      cur_tac->op == TAC_OP::STORE_PTR);

        if (cur_tac->b && cur_tac->b->type == SYM_TYPE::VAR && !is_pointer_op)
        {
            auto found_copy = copy_map.find(cur_tac->b);
            if (found_copy != copy_map.end())
            {
                cur_tac->b = found_copy->second;
                changed = true;
            }
        }

        if (cur_tac->c && cur_tac->c->type == SYM_TYPE::VAR && !is_pointer_op)
        {
            auto found_copy = copy_map.find(cur_tac->c);
            if (found_copy != copy_map.end())
            {
                cur_tac->c = found_copy->second;
                changed = true;
            }
        }

        cur_tac = cur_tac->next;
    }

    return changed;
}

// Common Subexpression Elimination
bool TACOptimizer::common_subexpression_elimination(std::shared_ptr<TAC> tac)
{
    bool changed = false;

    // map expression key -> result symbol
    std::unordered_map<std::string, std::shared_ptr<SYM>> expr_map;

    auto sym_repr = [](const std::shared_ptr<SYM>& s) -> std::string {
        if (!s) return "#";
        if (s->type == SYM_TYPE::VAR)
        {
            // address-based id is stable for same SYM shared_ptr
            std::ostringstream oss;
            oss << "v@" << s.get();
            return oss.str();
        }
        else if (s->type == SYM_TYPE::CONST_INT)
        {
            return std::to_string(std::get<int>(s->value));
        }
        else if (s->type == SYM_TYPE::CONST_CHAR)
        {
            int v = (int)std::get<char>(s->value);
            return std::to_string(v);
        }
        else
        {
            std::ostringstream oss;
            oss << "o@" << s.get();
            return oss.str();
        }
    };

    auto key_for = [&](std::shared_ptr<TAC> t)->std::string {
        if (!t) return std::string();
        // only handle pure binary ops
        switch (t->op)
        {
            case TAC_OP::ADD:
            case TAC_OP::SUB:
            case TAC_OP::MUL:
            case TAC_OP::DIV:
            case TAC_OP::EQ:
            case TAC_OP::NE:
            case TAC_OP::LT:
            case TAC_OP::LE:
            case TAC_OP::GT:
            case TAC_OP::GE:
            {
                std::string ob = sym_repr(t->b);
                std::string oc = sym_repr(t->c);
                // normalize commutative ops
                if (t->op == TAC_OP::ADD || t->op == TAC_OP::MUL || t->op == TAC_OP::EQ || t->op == TAC_OP::NE)
                {
                    if (oc < ob) std::swap(ob, oc);
                }
                std::ostringstream oss;
                oss << (int)t->op << ':' << ob << ':' << oc;
                return oss.str();
            }
            default:
                return std::string();
        }
    };

    auto cur_tac = tac;
    while (cur_tac != nullptr)
    {
        // if this is a binary pure op that we can hash
        std::string key = key_for(cur_tac);
        if (!key.empty() && cur_tac->a && cur_tac->b && cur_tac->c)
        {
            // don't touch pointer related operations
            bool is_pointer_op = (cur_tac->op == TAC_OP::ADDR || cur_tac->op == TAC_OP::LOAD_PTR || cur_tac->op == TAC_OP::STORE_PTR);
            if (!is_pointer_op)
            {
                auto expr_it = expr_map.find(key);
                if (expr_it != expr_map.end())
                {
                    // replace this instruction with a copy from previous result
                    cur_tac->op = TAC_OP::COPY;
                    cur_tac->b = expr_it->second;
                    cur_tac->c = nullptr;
                    changed = true;
                }
                else
                {
                    // record result symbol for this expression
                    expr_map[key] = cur_tac->a;
                }
            }
        }

        // if this instruction assigns to a variable, invalidate any expressions depending on it
        if (cur_tac->a && cur_tac->a->type == SYM_TYPE::VAR)
        {
            std::string varid;
            {
                std::ostringstream tmp_oss; tmp_oss << "v@" << cur_tac->a.get(); varid = tmp_oss.str();
            }
            // remove any expr whose key contains varid
            for (auto expr_it = expr_map.begin(); expr_it != expr_map.end(); )
            {
                if (expr_it->first.find(varid) != std::string::npos)
                {
                    expr_it = expr_map.erase(expr_it);
                }
                else ++expr_it;
            }
        }

        cur_tac = cur_tac->next;
    }

    return changed;
}

bool TACOptimizer::dead_code_elimination(std::shared_ptr<TAC> tac)
{
    bool changed = false;

    // 收集所有被使用的变量
    std::unordered_set<std::shared_ptr<SYM>> used_vars;

    auto cur_tac = tac;
    while (cur_tac != nullptr)
    {
        // 记录作为操作数使用的变量
        if (cur_tac->b)
        {
            used_vars.insert(cur_tac->b);
        }
        if (cur_tac->c)
        {
            used_vars.insert(cur_tac->c);
        }

        // 特殊指令（如 OUTPUT, RETURN, IFZ）中的目标也被认为是使用
        if (cur_tac->op == TAC_OP::OUTPUT || cur_tac->op == TAC_OP::RETURN ||
            cur_tac->op == TAC_OP::IFZ || cur_tac->op == TAC_OP::ACTUAL)
        {
            if (cur_tac->a)
            {
                used_vars.insert(cur_tac->a);
            }
        }

        cur_tac = cur_tac->next;
    }

    // 删除未使用的赋值
    cur_tac = tac;
    while (cur_tac != nullptr)
    {
        auto next_tac = cur_tac->next;

        if ((cur_tac->op == TAC_OP::COPY || cur_tac->op == TAC_OP::ADD ||
             cur_tac->op == TAC_OP::SUB || cur_tac->op == TAC_OP::MUL ||
             cur_tac->op == TAC_OP::DIV || cur_tac->op == TAC_OP::NEG ||
             cur_tac->op == TAC_OP::EQ || cur_tac->op == TAC_OP::NE || cur_tac->op == TAC_OP::LT ||
             cur_tac->op == TAC_OP::LE || cur_tac->op == TAC_OP::GT || cur_tac->op == TAC_OP::GE) ||
            (cur_tac->op == TAC_OP::VAR && cur_tac->a && cur_tac->a->type == SYM_TYPE::VAR))
        {
            if (used_vars.find(cur_tac->a) == used_vars.end())
            {
                // 删除该指令
                if (cur_tac->prev)
                {
                    cur_tac->prev->next = cur_tac->next;
                }
                if (cur_tac->next)
                {
                    cur_tac->next->prev = cur_tac->prev;
                }
                changed = true;
            }
        }

        cur_tac = next_tac;
    }

    return changed;
}

void TACOptimizer::optimize_block(std::shared_ptr<BasicBlock> block)
{
    auto start_tac = block->start;
    bool changed = true;
    int iteration_count = 0;
    const int MAX_ITERATIONS = 10; // 最多迭代次数

    while (changed && iteration_count < MAX_ITERATIONS)
    {
        // Keep this loop conservative: avoid aggressive propagation that
        // may incorrectly replace variables which are modified in loops.
        // We run a smaller, safer set of passes here: folding, CSE and DCE.
        changed = false;
        iteration_count++;

        // constant_folding is safe (only folds when both operands are constants)
        if (constant_folding(start_tac))
        {
            changed = true;
        }

        // conservative constant propagation (intrablock only). We avoid
        // propagating into IFZ (see above) to prevent changing loop/branch
        // conditions. This is a safer incremental re-enablement compared to
        // fully global propagation.
        if (constant_propagation(start_tac))
        {
            changed = true;
        }

        // copy propagation within block
        if (copy_propagation(start_tac))
        {
            changed = true;
        }

        // common subexpression elimination (intra-block, conservative)
        if (common_subexpression_elimination(start_tac))
        {
            changed = true;
        }

        // dead code elimination to remove trivially unused temporaries
        if (dead_code_elimination(start_tac))
        {
            changed = true;
        }
    }
}

void TACOptimizer::optimize()
{
    block_builder.build();
    block_builder.print_basic_blocks(std::clog);
    auto blocks = block_builder.get_basic_blocks();

    for (auto& block : blocks)
    {
        optimize_block(block);
    }
}