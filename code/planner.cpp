#include <chrono>
#include <fstream>
#include <iostream>
// #include <boost/functional/hash.hpp>
#include <algorithm>
#include <list>
#include <queue>
#include <regex>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

#define SYMBOLS 0
#define INITIAL 1
#define GOAL 2
#define ACTIONS 3
#define ACTION_DEFINITION 4
#define ACTION_PRECONDITION 5
#define ACTION_EFFECT 6

class GroundedCondition;
class Condition;
class GroundedAction;
class Action;
class Env;

using namespace std;

bool print_status = true;

class GroundedCondition {
private:
  string predicate;
  list<string> arg_values;
  bool truth = true;

public:
  GroundedCondition(string predicate, list<string> arg_values,
                    bool truth = true) {
    this->predicate = predicate;
    this->truth = truth; // fixed
    for (string l : arg_values) {
      this->arg_values.push_back(l);
    }
  }

  GroundedCondition(const GroundedCondition &gc) {
    this->predicate = gc.predicate;
    this->truth = gc.truth; // fixed
    for (string l : gc.arg_values) {
      this->arg_values.push_back(l);
    }
  }

  string get_predicate() const { return this->predicate; }
  list<string> get_arg_values() const { return this->arg_values; }

  bool get_truth() const { return this->truth; }

  friend ostream &operator<<(ostream &os, const GroundedCondition &pred) {
    os << pred.toString() << " ";
    return os;
  }

  bool operator==(const GroundedCondition &rhs) const {
    if (this->predicate != rhs.predicate ||
        this->arg_values.size() != rhs.arg_values.size())
      return false;

    auto lhs_it = this->arg_values.begin();
    auto rhs_it = rhs.arg_values.begin();

    while (lhs_it != this->arg_values.end() && rhs_it != rhs.arg_values.end()) {
      if (*lhs_it != *rhs_it)
        return false;
      ++lhs_it;
      ++rhs_it;
    }

    if (this->truth != rhs.get_truth()) // fixed
      return false;

    return true;
  }

  string toString() const {
    string temp = "";
    temp += this->predicate;
    temp += "(";
    for (string l : this->arg_values) {
      temp += l + ",";
    }
    temp = temp.substr(0, temp.length() - 1);
    temp += ")";
    return temp;
  }
};

struct GroundedConditionComparator {
  bool operator()(const GroundedCondition &lhs,
                  const GroundedCondition &rhs) const {
    return lhs == rhs;
  }
};

struct GroundedConditionHasher {
  size_t operator()(const GroundedCondition &gcond) const {
    return hash<string>{}(gcond.toString());
  }
};

class Condition {
private:
  string predicate;
  list<string> args;
  bool truth;

public:
  Condition(string pred, list<string> args, bool truth) {
    this->predicate = pred;
    this->truth = truth;
    for (string ar : args) {
      this->args.push_back(ar);
    }
  }

  const string &get_predicate() const { return this->predicate; }

  const list<string> &get_args() const { return this->args; }

  const bool &get_truth() const { return this->truth; }

  friend ostream &operator<<(ostream &os, const Condition &cond) {
    os << cond.toString() << " ";
    return os;
  }

  bool operator==(const Condition &rhs) const // fixed
  {

    if (this->predicate != rhs.predicate ||
        this->args.size() != rhs.args.size())
      return false;

    auto lhs_it = this->args.begin();
    auto rhs_it = rhs.args.begin();

    while (lhs_it != this->args.end() && rhs_it != rhs.args.end()) {
      if (*lhs_it != *rhs_it)
        return false;
      ++lhs_it;
      ++rhs_it;
    }

    if (this->truth != rhs.get_truth())
      return false;

    return true;
  }

  string toString() const {
    string temp = "";
    if (!this->truth)
      temp += "!";
    temp += this->predicate;
    temp += "(";
    for (string l : this->args) {
      temp += l + ",";
    }
    temp = temp.substr(0, temp.length() - 1);
    temp += ")";
    return temp;
  }
};

struct ConditionComparator {
  bool operator()(const Condition &lhs, const Condition &rhs) const {
    return lhs == rhs;
  }
};

struct ConditionHasher {
  size_t operator()(const Condition &cond) const {
    return hash<string>{}(cond.toString());
  }
};

class Action {
private:
  string name;
  list<string> args;
  unordered_set<Condition, ConditionHasher, ConditionComparator> preconditions;
  unordered_set<Condition, ConditionHasher, ConditionComparator> effects;

public:
  Action(
      string name, list<string> args,
      unordered_set<Condition, ConditionHasher, ConditionComparator>
          &preconditions,
      unordered_set<Condition, ConditionHasher, ConditionComparator> &effects) {
    this->name = name;
    for (string l : args) {
      this->args.push_back(l);
    }
    for (Condition pc : preconditions) {
      this->preconditions.insert(pc);
    }
    for (Condition pc : effects) {
      this->effects.insert(pc);
    }
  }
  const string &get_name() const { return this->name; }
  const list<string> &get_args() const { return this->args; }
  const unordered_set<Condition, ConditionHasher, ConditionComparator> &
  get_preconditions() const {
    return this->preconditions;
  }
  const unordered_set<Condition, ConditionHasher, ConditionComparator> &
  get_effects() const {
    return this->effects;
  }

  bool operator==(const Action &rhs) const {
    if (this->get_name() != rhs.get_name() ||
        this->get_args().size() != rhs.get_args().size())
      return false;

    return true;
  }

  friend ostream &operator<<(ostream &os, const Action &ac) {
    os << ac.toString() << endl;
    os << "Precondition: ";
    for (Condition precond : ac.get_preconditions())
      os << precond;
    os << endl;
    os << "Effect: ";
    for (Condition effect : ac.get_effects())
      os << effect;
    os << endl;
    return os;
  }

  string toString() const {
    string temp = "";
    temp += this->get_name();
    temp += "(";
    for (string l : this->get_args()) {
      temp += l + ",";
    }
    temp = temp.substr(0, temp.length() - 1);
    temp += ")";
    return temp;
  }
};

struct ActionComparator {
  bool operator()(const Action &lhs, const Action &rhs) const {
    return lhs == rhs;
  }
};

struct ActionHasher {
  size_t operator()(const Action &ac) const {
    return hash<string>{}(ac.get_name());
  }
};

class Env {
private:
  unordered_set<GroundedCondition, GroundedConditionHasher,
                GroundedConditionComparator>
      initial_conditions;
  unordered_set<GroundedCondition, GroundedConditionHasher,
                GroundedConditionComparator>
      goal_conditions;
  unordered_set<Action, ActionHasher, ActionComparator> actions;
  unordered_set<string> symbols;

public:
  void remove_initial_condition(GroundedCondition gc) {
    this->initial_conditions.erase(gc);
  }
  void add_initial_condition(GroundedCondition gc) {
    this->initial_conditions.insert(gc);
  }
  void add_goal_condition(GroundedCondition gc) {
    this->goal_conditions.insert(gc);
  }
  void remove_goal_condition(GroundedCondition gc) {
    this->goal_conditions.erase(gc);
  }
  void add_symbol(string symbol) { symbols.insert(symbol); }
  void add_symbols(list<string> symbols) {
    for (string l : symbols)
      this->symbols.insert(l);
  }
  void add_action(Action action) { this->actions.insert(action); }

  const Action &get_action(string name) {
    for (const Action &a : this->actions) {
      if (a.get_name() == name)
        return a;
    }
    throw runtime_error("Action " + name + " not found!");
  }
  unordered_set<string> get_symbols() const { return this->symbols; }

  friend ostream &operator<<(ostream &os, const Env &w) {
    os << "***** Environment *****" << endl << endl;
    os << "Symbols: ";
    for (string s : w.get_symbols())
      os << s + ",";
    os << endl;
    os << "Initial conditions: ";
    for (GroundedCondition s : w.initial_conditions)
      os << s;
    os << endl;
    os << "Goal conditions: ";
    for (GroundedCondition g : w.goal_conditions)
      os << g;
    os << endl;
    os << "Actions:" << endl;
    for (Action g : w.actions)
      os << g << endl;
    cout << "***** Environment Created! *****" << endl;
    return os;
  }
  const unordered_set<GroundedCondition, GroundedConditionHasher,
                      GroundedConditionComparator> &
  get_start() {
    return this->initial_conditions;
  }
  const unordered_set<GroundedCondition, GroundedConditionHasher,
                      GroundedConditionComparator> &
  get_goal() {
    return this->goal_conditions;
  }
  const unordered_set<Action, ActionHasher, ActionComparator> &get_actions() {
    return this->actions;
  }
};

class GroundedAction {
private:
  string name;
  list<string> arg_values;

public:
  GroundedAction(string name, list<string> arg_values) {
    this->name = name;
    for (string ar : arg_values) {
      this->arg_values.push_back(ar);
    }
  }

  const string &get_name() const { return this->name; }

  const list<string> &get_arg_values() const { return this->arg_values; }

  bool operator==(const GroundedAction &rhs) const {
    if (this->name != rhs.name ||
        this->arg_values.size() != rhs.arg_values.size())
      return false;

    auto lhs_it = this->arg_values.begin();
    auto rhs_it = rhs.arg_values.begin();

    while (lhs_it != this->arg_values.end() && rhs_it != rhs.arg_values.end()) {
      if (*lhs_it != *rhs_it)
        return false;
      ++lhs_it;
      ++rhs_it;
    }
    return true;
  }

  friend ostream &operator<<(ostream &os, const GroundedAction &gac) {
    os << gac.toString() << " ";
    return os;
  }

  string toString() const {
    string temp = "";
    temp += this->name;
    temp += "(";
    for (string l : this->arg_values) {
      temp += l + ",";
    }
    temp = temp.substr(0, temp.length() - 1);
    temp += ")";
    return temp;
  }
};

list<string> parse_symbols(string symbols_str) {
  list<string> symbols;
  size_t pos = 0;
  string delimiter = ",";
  while ((pos = symbols_str.find(delimiter)) != string::npos) {
    string symbol = symbols_str.substr(0, pos);
    symbols_str.erase(0, pos + delimiter.length());
    symbols.push_back(symbol);
  }
  symbols.push_back(symbols_str);
  return symbols;
}

Env *create_env(char *filename) {
  ifstream input_file(filename);
  Env *env = new Env();
  regex symbolStateRegex("symbols:", regex::icase);
  regex symbolRegex("([a-zA-Z0-9_, ]+) *");
  regex initialConditionRegex("initialconditions:(.*)", regex::icase);
  regex conditionRegex("(!?[A-Z][a-zA-Z_]*) *\\( *([a-zA-Z0-9_, ]+) *\\)");
  regex goalConditionRegex("goalconditions:(.*)", regex::icase);
  regex actionRegex("actions:", regex::icase);
  regex precondRegex("preconditions:(.*)", regex::icase);
  regex effectRegex("effects:(.*)", regex::icase);
  int parser = SYMBOLS;

  unordered_set<Condition, ConditionHasher, ConditionComparator> preconditions;
  unordered_set<Condition, ConditionHasher, ConditionComparator> effects;
  string action_name;
  string action_args;

  string line;
  if (input_file.is_open()) {
    while (getline(input_file, line)) {
      string::iterator end_pos = remove(line.begin(), line.end(), ' ');
      line.erase(end_pos, line.end());

      if (line == "")
        continue;

      if (parser == SYMBOLS) {
        smatch results;
        if (regex_search(line, results, symbolStateRegex)) {
          line = line.substr(8);
          sregex_token_iterator iter(line.begin(), line.end(), symbolRegex, 0);
          sregex_token_iterator end;

          env->add_symbols(parse_symbols(iter->str())); // fixed

          parser = INITIAL;
        } else {
          cout << "Symbols are not specified correctly." << endl;
          throw;
        }
      } else if (parser == INITIAL) {
        const char *line_c = line.c_str();
        if (regex_match(line_c, initialConditionRegex)) {
          const std::vector<int> submatches = {1, 2};
          sregex_token_iterator iter(line.begin(), line.end(), conditionRegex,
                                     submatches);
          sregex_token_iterator end;

          while (iter != end) {
            // name
            string predicate = iter->str();
            iter++;
            // args
            string args = iter->str();
            iter++;

            if (predicate[0] == '!') {
              env->remove_initial_condition(
                  GroundedCondition(predicate.substr(1), parse_symbols(args)));
            } else {
              env->add_initial_condition(
                  GroundedCondition(predicate, parse_symbols(args)));
            }
          }

          parser = GOAL;
        } else {
          cout << "Initial conditions not specified correctly." << endl;
          throw;
        }
      } else if (parser == GOAL) {
        const char *line_c = line.c_str();
        if (regex_match(line_c, goalConditionRegex)) {
          const std::vector<int> submatches = {1, 2};
          sregex_token_iterator iter(line.begin(), line.end(), conditionRegex,
                                     submatches);
          sregex_token_iterator end;

          while (iter != end) {
            // name
            string predicate = iter->str();
            iter++;
            // args
            string args = iter->str();
            iter++;

            if (predicate[0] == '!') {
              env->remove_goal_condition(
                  GroundedCondition(predicate.substr(1), parse_symbols(args)));
            } else {
              env->add_goal_condition(
                  GroundedCondition(predicate, parse_symbols(args)));
            }
          }

          parser = ACTIONS;
        } else {
          cout << "Goal conditions not specified correctly." << endl;
          throw;
        }
      } else if (parser == ACTIONS) {
        const char *line_c = line.c_str();
        if (regex_match(line_c, actionRegex)) {
          parser = ACTION_DEFINITION;
        } else {
          cout << "Actions not specified correctly." << endl;
          throw;
        }
      } else if (parser == ACTION_DEFINITION) {
        const char *line_c = line.c_str();
        if (regex_match(line_c, conditionRegex)) {
          const std::vector<int> submatches = {1, 2};
          sregex_token_iterator iter(line.begin(), line.end(), conditionRegex,
                                     submatches);
          sregex_token_iterator end;
          // name
          action_name = iter->str();
          iter++;
          // args
          action_args = iter->str();
          iter++;

          parser = ACTION_PRECONDITION;
        } else {
          cout << "Action not specified correctly." << endl;
          throw;
        }
      } else if (parser == ACTION_PRECONDITION) {
        const char *line_c = line.c_str();
        if (regex_match(line_c, precondRegex)) {
          const std::vector<int> submatches = {1, 2};
          sregex_token_iterator iter(line.begin(), line.end(), conditionRegex,
                                     submatches);
          sregex_token_iterator end;

          while (iter != end) {
            // name
            string predicate = iter->str();
            iter++;
            // args
            string args = iter->str();
            iter++;

            bool truth;

            if (predicate[0] == '!') {
              predicate = predicate.substr(1);
              truth = false;
            } else {
              truth = true;
            }

            Condition precond(predicate, parse_symbols(args), truth);
            preconditions.insert(precond);
          }

          parser = ACTION_EFFECT;
        } else {
          cout << "Precondition not specified correctly." << endl;
          throw;
        }
      } else if (parser == ACTION_EFFECT) {
        const char *line_c = line.c_str();
        if (regex_match(line_c, effectRegex)) {
          const std::vector<int> submatches = {1, 2};
          sregex_token_iterator iter(line.begin(), line.end(), conditionRegex,
                                     submatches);
          sregex_token_iterator end;

          while (iter != end) {
            // name
            string predicate = iter->str();
            iter++;
            // args
            string args = iter->str();
            iter++;

            bool truth;

            if (predicate[0] == '!') {
              predicate = predicate.substr(1);
              truth = false;
            } else {
              truth = true;
            }

            Condition effect(predicate, parse_symbols(args), truth);
            effects.insert(effect);
          }

          env->add_action(Action(action_name, parse_symbols(action_args),
                                 preconditions, effects));

          preconditions.clear();
          effects.clear();
          parser = ACTION_DEFINITION;
        } else {
          cout << "Effects not specified correctly." << endl;
          throw;
        }
      }
    }
    input_file.close();
  }

  else
    cout << "Unable to open file";

  return env;
}
struct Node {
  unordered_set<GroundedCondition, GroundedConditionHasher,
                GroundedConditionComparator>
      state;
  int f;
  int h;
  int g;
  Node *parent;
  GroundedAction preceeding_action;
  Node(const unordered_set<GroundedCondition, GroundedConditionHasher,
                           GroundedConditionComparator> &s,
       int g, int h, Node *parent, GroundedAction GA)
      : state(s), g(g), h(h), f(g + h), parent(parent), preceeding_action(GA) {}
};
/* Returns true if A >= B */
struct NodeComparator {
  bool operator()(const Node *A, const Node *B) const { return A->f > B->f; }
};
/* Function returns true if the passed GroundedAction generates a
 * valid successor from Node curr */
bool ActionValid(Node *curr, GroundedAction ga, Env *env) {
  const Action &a = env->get_action(ga.get_name());

  /* Maps GroundedAction's arguments to their generic names
   * so they can be easily passed into the GroundedCondition
   * constructor for each precondition*/
  unordered_map<string, string> arg_map;
  list<string> generic_args = a.get_args();
  list<string> specific_args = ga.get_arg_values();

  auto gen_it = generic_args.begin();
  auto spec_it = specific_args.begin();

  while (gen_it != generic_args.end() && spec_it != specific_args.end()) {
    arg_map[*gen_it] = *spec_it; // e.g., arg_map["x"] = "Table"
    ++gen_it;
    ++spec_it;
  }

  /* Check preconditions */
  const unordered_set<Condition, ConditionHasher, ConditionComparator> &pre =
      a.get_preconditions();
  for (const Condition &c : pre) {

    /* Make a list out of the args that this Condition wants */
    list<string> translated_args;
    for (const string &gen_arg : c.get_args()) {
      auto it = arg_map.find(gen_arg);
      translated_args.push_back(it != arg_map.end() ? it->second : gen_arg);
    }

    /* Instantiate a GroundedCondition to represent this precondition */
    GroundedCondition check(c.get_predicate(), translated_args, c.get_truth());

    /* check if it is in our current state */
    bool is_in_state = (curr->state.find(check) != curr->state.end());

    if (c.get_truth() == true) {
      /* Positive Precondition */
      if (!is_in_state)
        return false;
    } else {
      /* Negative Precondition */
      if (is_in_state)
        return false;
    }
  }
  return true;
}
void generate_combinations(const Action &action, const vector<string> &symbols,
                           int depth, list<string> &current_args,
                           vector<GroundedAction> &all_grounded) {
  // Base Case: We have filled all the argument slots for this action
  if (depth == action.get_args().size()) {
    all_grounded.push_back(GroundedAction(action.get_name(), current_args));
    return;
  }

  // Recursive Step: Try putting every symbol into the current slot
  for (const string &sym : symbols) {
    current_args.push_back(sym); // Choose
    generate_combinations(action, symbols, depth + 1, current_args,
                          all_grounded); // Explore
    current_args.pop_back();             // Un-choose (Backtrack)
  }
}
bool GoalMet(Node *curr, Env *env) {
  for (const GroundedCondition &g : env->get_goal()) {
    // Check if the positive version of this predicate is in the current state
    bool is_in_state = (curr->state.find(g) != curr->state.end());

    if (g.get_truth()) {
      // Goal says this must be TRUE, so it must be in the set
      if (!is_in_state)
        return false;
    } else {
      // Goal says this must be FALSE, so it must NOT be in the set
      if (is_in_state)
        return false;
    }
  }
  return true;
}
string
StateToString(const unordered_set<GroundedCondition, GroundedConditionHasher,
                                  GroundedConditionComparator> &state) {
  vector<string> conditions;
  for (const GroundedCondition &gc : state) {
    conditions.push_back(gc.toString());
  }
  // Sort them alphabetically so the order of the set doesn't change the string
  sort(conditions.begin(), conditions.end());

  string res = "";
  for (const string &s : conditions) {
    res += s;
  }
  return res;
}
int CalculateHeuristic(
    const unordered_set<GroundedCondition, GroundedConditionHasher,
                        GroundedConditionComparator> &state,
    Env *env, int max_pos_effects) {
  int unsatisfied_goals = 0;
  for (const GroundedCondition &g : env->get_goal()) {
    bool is_in_state = (state.find(g) != state.end());

    if (g.get_truth() && !is_in_state)
      unsatisfied_goals++;
    else if (!g.get_truth() && is_in_state)
      unsatisfied_goals++;
  }

  // Use ceiling division to round up (e.g., 3 goals / 2 max effects = 2 steps
  // minimum) Integer math trick for ceiling division: (A + B - 1) / B
  return (unsatisfied_goals + max_pos_effects - 1) / max_pos_effects;
}
list<GroundedAction> planner(Env *env) {
  std::priority_queue<Node *, std::vector<Node *>, NodeComparator>
      pq;                             /* pq for A* */
  std::vector<Node *> MasterNodeList; /* Just for memory cleanup */
  Node *start =
      new Node(env->get_start(), 0, 0, NULL, GroundedAction("START", {}));
  pq.push(start);
  MasterNodeList.push_back(start);
  vector<string> symbols;
  for (const string &s : env->get_symbols()) {
    symbols.push_back(s);
  }

  // 2. Pre-generate EVERY possible GroundedAction
  vector<GroundedAction> all_possible_actions;
  const auto &actions = env->get_actions();
  for (const Action &a : actions) {
    list<string> current_args;
    generate_combinations(a, symbols, 0, current_args, all_possible_actions);
  }

  cout << "Total possible actions: " << all_possible_actions.size() << endl;
  // 1. AUTOMATICALLY FIND DYNAMIC PREDICATES
  // If a predicate is ever an effect, it's dynamic. If not, it's static.
  unordered_set<string> dynamic_predicates;
  for (const Action &a : actions) {
    for (const Condition &effect : a.get_effects()) {
      dynamic_predicates.insert(effect.get_predicate());
    }
  }

  // 2. PRUNE IMPOSSIBLE ACTIONS
  vector<GroundedAction> pruned_actions;
  const auto &start_state = env->get_start();

  for (const GroundedAction &ga : all_possible_actions) {
    bool permanently_impossible = false;
    const Action &a = env->get_action(ga.get_name());

    // Build the argument map (just like in ActionValid)
    unordered_map<string, string> arg_map;
    auto gen_it = a.get_args().begin();
    auto spec_it = ga.get_arg_values().begin();
    while (gen_it != a.get_args().end() &&
           spec_it != ga.get_arg_values().end()) {
      arg_map[*gen_it] = *spec_it;
      ++gen_it;
      ++spec_it;
    }

    // Check ONLY the static preconditions against the start state
    for (const Condition &pre : a.get_preconditions()) {
      // If this precondition's predicate is NOT in the dynamic set, it's static
      if (dynamic_predicates.find(pre.get_predicate()) ==
          dynamic_predicates.end()) {

        // Translate args
        list<string> translated_args;
        for (const string &gen_arg : pre.get_args()) {
          auto it = arg_map.find(gen_arg);
          translated_args.push_back(it != arg_map.end() ? it->second : gen_arg);
        }

        GroundedCondition check(pre.get_predicate(), translated_args,
                                pre.get_truth());
        bool is_in_start = (start_state.find(check) != start_state.end());

        if (pre.get_truth() && !is_in_start) {
          permanently_impossible = true;
          break;
        } else if (!pre.get_truth() && is_in_start) {
          permanently_impossible = true;
          break;
        }
      }
    }

    // If it passed the static checks, keep it!
    if (!permanently_impossible) {
      pruned_actions.push_back(ga);
    }
  }

  // Overwrite the massive list with our cleanly pruned list
  all_possible_actions = pruned_actions;

  cout << "Total possible actions: " << all_possible_actions.size() << endl;
  // 3. START THE SEARCH
  int expanded_states = 0;
  unordered_set<string> closed_list;
  int max_positive_effects = 1; // Default to 1 to prevent division by zero
  for (const Action &a : actions) {
    int pos_effects = 0;
    for (const Condition &effect : a.get_effects()) {
      if (effect.get_truth() == true) {
        pos_effects++;
      }
    }
    if (pos_effects > max_positive_effects) {
      max_positive_effects = pos_effects;
    }
  }
  while (!pq.empty()) {
    Node *curr = pq.top();
    pq.pop();

    // Cycle Prevention
    string state_str = StateToString(curr->state);
    if (closed_list.find(state_str) != closed_list.end()) {
      continue;
    }
    closed_list.insert(state_str);
    expanded_states++;

    // Goal Check
    if (GoalMet(curr, env)) {
      cout << "States Expanded: " << expanded_states << endl;

      list<GroundedAction> plan;
      Node *trace = curr;
      while (trace->parent != NULL) {
        plan.push_front(trace->preceeding_action);
        trace = trace->parent;
      }
      return plan;
    }

    // State Expansion
    for (const GroundedAction &ga : all_possible_actions) {
      if (ActionValid(curr, ga, env)) {
        const Action &a = env->get_action(ga.get_name());

        unordered_map<string, string> arg_map;
        auto gen_it = a.get_args().begin();
        auto spec_it = ga.get_arg_values().begin();
        while (gen_it != a.get_args().end() &&
               spec_it != ga.get_arg_values().end()) {
          arg_map[*gen_it] = *spec_it;
          ++gen_it;
          ++spec_it;
        }

        auto next_state = curr->state;

        for (const Condition &effect : a.get_effects()) {
          list<string> translated_args;
          for (const string &gen_arg : effect.get_args()) {
            auto it = arg_map.find(gen_arg);              // ← changed
            translated_args.push_back(it != arg_map.end() // ← changed
                                          ? it->second
                                          : gen_arg);
          }

          GroundedCondition new_fact(effect.get_predicate(), translated_args,
                                     true);

          if (effect.get_truth() == true) {
            next_state.insert(new_fact);
          } else {
            next_state.erase(new_fact);
          }
        }

        int g = curr->g + 1;
        int h = CalculateHeuristic(
            next_state, env,
            max_positive_effects); // Baseline: No heuristic yet

        Node *child = new Node(next_state, g, h, curr, ga);
        pq.push(child);
        MasterNodeList.push_back(child);
      }
    }
  }

  cout << "Queue empty. No plan found." << endl;
  return list<GroundedAction>();
}

int main(int argc, char *argv[]) {
  // DO NOT CHANGE THIS FUNCTION
  char *filename = (char *)("example.txt");
  if (argc > 1)
    filename = argv[1];

  cout << "Environment: " << filename << endl << endl;
  Env *env = create_env(filename);
  if (print_status) {
    cout << *env;
  }
  auto start_time = chrono::high_resolution_clock::now();
  list<GroundedAction> actions = planner(env);
  auto end_time = chrono::high_resolution_clock::now();
  auto duration =
      chrono::duration_cast<chrono::milliseconds>(end_time - start_time);
  cout << "Time taken: " << duration.count() << " ms" << endl;
  cout << "\nPlan: " << endl;
  for (GroundedAction gac : actions) {
    cout << gac << endl;
  }

  return 0;
}
