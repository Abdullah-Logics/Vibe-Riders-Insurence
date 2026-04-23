#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>
#include <iostream>
#include <string.h>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <iomanip>
using namespace std;

class policy;
class Customer;
class Workshop;
class Salesperson;
class Surveyor;
class Manager;
class Claim;

class FileManager
{
public:
    static void writeToFile(const string &filename, const string &data, bool append = true)
    {
        ofstream file(filename, append ? ios::app : ios::trunc);
        if (file.is_open())
        {
            file << data << "\n";
            file.close();
        }
    }

    static vector<string> readLines(const string &filename)
    {
        vector<string> lines;
        ifstream file(filename);
        string line;
        while (getline(file, line))
        {
            if (!line.empty())
                lines.push_back(line);
        }
        return lines;
    }

    static void overwriteFile(const string &filename, const vector<string> &lines)
    {
        ofstream file(filename, ios::trunc);
        for (const auto &l : lines)
            file << l << "\n";
    }

    static string getField(const string &line, int index)
    {
        stringstream ss(line);
        string token;
        int i = 0;
        while (getline(ss, token, '|'))
        {
            if (i == index)
                return token;
            i++;
        }
        return "";
    }

    static bool fileExists(const string &filename)
    {
        ifstream f(filename);
        return f.good();
    }
};

class User
{
protected:
    int id;
    string name;
    string password;
    string role;

public:
    User(int id, string name, string password = "", string role = "")
        : id(id), name(name), password(password), role(role) {}

    virtual ~User() {}

    int getId() const { return id; }
    string getName() const { return name; }
    string getPassword() const { return password; }
    string getRole() const { return role; }
    void setName(string n) { name = n; }
};

class vehicle
{
private:
    int vehicleID;
    string make;
    string model;
    int year;
    string color;
    string type;

public:
    vehicle() : vehicleID(0), year(0) {}
    vehicle(int vehicleID, string make, string model, int year, string color, string type)
        : vehicleID(vehicleID), make(make), model(model), year(year), color(color), type(type) {}

    int getVehicleID() const { return vehicleID; }
    string getMake() const { return make; }
    string getModel() const { return model; }
    int getYear() const { return year; }
    string getColor() const { return color; }
    string getType() const { return type; }

    string serialize() const
    {
        return to_string(vehicleID) + "|" + make + "|" + model + "|" +
               to_string(year) + "|" + color + "|" + type;
    }

    static vehicle deserialize(const string &data)
    {
        vehicle v;
        v.vehicleID = stoi(FileManager::getField(data, 0));
        v.make      = FileManager::getField(data, 1);
        v.model     = FileManager::getField(data, 2);
        v.year      = stoi(FileManager::getField(data, 3));
        v.color     = FileManager::getField(data, 4);
        v.type      = FileManager::getField(data, 5);
        return v;
    }

    void display() const
    {
        cout << "  Vehicle ID : " << vehicleID << "\n"
             << "  Make       : " << make << "\n"
             << "  Model      : " << model << "\n"
             << "  Year       : " << year << "\n"
             << "  Color      : " << color << "\n"
             << "  Type       : " << type << "\n";
    }
};

class State
{
public:
    virtual string getStateName() const = 0;
    virtual ~State() {}
};

class acceptedClaim : public State
{
public:
    string getStateName() const override { return "Accepted"; }
};

class rejectedClaim : public State
{
public:
    string getStateName() const override { return "Rejected"; }
};

class pendingClaim : public State
{
public:
    string getStateName() const override { return "Pending"; }
};

static State *stateFromString(const string &s)
{
    if (s == "Accepted") return new acceptedClaim();
    if (s == "Rejected") return new rejectedClaim();
    return new pendingClaim();
}

class Workshop
{
private:
    static int idCounter;
    int id;
    string name;
    string location;

public:
    Workshop() : id(0) {}
    Workshop(string name, string location)
        : id(idCounter++), name(name), location(location) {}
    Workshop(int id, string name, string location)
        : id(id), name(name), location(location) {}

    int getId() const { return id; }
    string getName() const { return name; }
    string getLocation() const { return location; }

    string serialize() const
    {
        return to_string(id) + "|" + name + "|" + location;
    }

    static Workshop deserialize(const string &line)
    {
        int wid      = stoi(FileManager::getField(line, 0));
        string wname = FileManager::getField(line, 1);
        string wloc  = FileManager::getField(line, 2);
        if (wid >= idCounter) idCounter = wid + 1;
        return Workshop(wid, wname, wloc);
    }

    void display() const
    {
        cout << "  Workshop ID : " << id << "\n"
             << "  Name        : " << name << "\n"
             << "  Location    : " << location << "\n";
    }
};

class Employee : public User
{
private:
    static int idCounter;
    float salary;

public:
    Employee(string name, string password = "", string role = "employee", float salary = 0)
        : User(idCounter++, name, password, role), salary(salary) {}

    Employee(int id, string name, string password, string role, float salary)
        : User(id, name, password, role), salary(salary)
    {
        if (id >= idCounter) idCounter = id + 1;
    }

    float getSalary() const { return salary; }

    string serialize() const
    {
        return to_string(id) + "|" + name + "|" + password + "|" + role + "|" + to_string(salary);
    }
};

class Manager : public Employee
{
public:
    Manager(string name, string password, float salary = 0)
        : Employee(name, password, "manager", salary) {}

    Manager(int id, string name, string password, float salary)
        : Employee(id, name, password, "manager", salary) {}
};

class Surveyor : public Employee
{
public:
    Surveyor(string name, string password, float salary = 0)
        : Employee(name, password, "surveyor", salary) {}

    Surveyor(int id, string name, string password, float salary)
        : Employee(id, name, password, "surveyor", salary) {}
};

class Salesperson : public Employee
{
private:
    vector<policy *> policies;
    string region;

public:
    Salesperson(string name, string password, string region = "", float salary = 0)
        : Employee(name, password, "salesperson", salary), region(region) {}

    Salesperson(int id, string name, string password, string region, float salary)
        : Employee(id, name, password, "salesperson", salary), region(region) {}

    string getRegion() const { return region; }

    string serialize() const
    {
        return to_string(id) + "|" + name + "|" + password + "|salesperson|" +
               to_string(getSalary()) + "|" + region;
    }
};

class Customer : public User
{
    static int idCounter;
    vector<policy *> policies;

public:
    Customer(string name, string password)
        : User(idCounter++, name, password, "customer") {}

    Customer(int id, string name, string password)
        : User(id, name, password, "customer")
    {
        if (id >= idCounter) idCounter = id + 1;
    }

    void addPolicy(policy *p) { policies.push_back(p); }
    vector<policy *> &getPolicies() { return policies; }

    string serialize() const
    {
        return to_string(id) + "|" + name + "|" + password + "|customer";
    }
};

class policy
{
private:
    int policyID;
    vehicle insuredVehicle;
    Salesperson *assignedSalesperson;
    Customer *policyHolder;
    string startDate;
    string endDate;
    float premium;
    static int idCounter;

public:
    policy(int policyID, vehicle insuredVehicle, Salesperson *assignedSalesperson,
           Customer *policyHolder, string startDate = "", string endDate = "", float premium = 0)
        : policyID(policyID), insuredVehicle(insuredVehicle),
          assignedSalesperson(assignedSalesperson), policyHolder(policyHolder),
          startDate(startDate), endDate(endDate), premium(premium)
    {
        if (policyID >= idCounter) idCounter = policyID + 1;
    }

    policy(vehicle insuredVehicle, Salesperson *assignedSalesperson,
           Customer *policyHolder, string startDate = "", string endDate = "", float premium = 0)
        : policyID(idCounter++), insuredVehicle(insuredVehicle),
          assignedSalesperson(assignedSalesperson), policyHolder(policyHolder),
          startDate(startDate), endDate(endDate), premium(premium) {}

    int getPolicyID() const { return policyID; }
    vehicle &getVehicle() { return insuredVehicle; }
    Salesperson *getSalesperson() const { return assignedSalesperson; }
    Customer *getPolicyHolder() const { return policyHolder; }
    string getStartDate() const { return startDate; }
    string getEndDate() const { return endDate; }
    float getPremium() const { return premium; }

    string serialize() const
    {
        int spID = assignedSalesperson ? assignedSalesperson->getId() : -1;
        int cID  = policyHolder ? policyHolder->getId() : -1;
        return to_string(policyID) + "|" + insuredVehicle.serialize() + "|" +
               to_string(spID) + "|" + to_string(cID) + "|" +
               startDate + "|" + endDate + "|" + to_string(premium);
    }

    void display() const
    {
        cout << "  Policy ID   : " << policyID << "\n"
             << "  Premium     : " << premium << "\n"
             << "  Start Date  : " << startDate << "\n"
             << "  End Date    : " << endDate << "\n";
        insuredVehicle.display();
    }
};

class Claim
{
private:
    int claimID;
    policy *relatedPolicy;
    string description;
    Customer *claimant;
    Workshop *assignedWorkshop;
    State *claimState;
    string dateSubmitted;
    float estimatedDamage;
    static int idCounter;

public:
    Claim(int claimID, policy *relatedPolicy, string description, Customer *claimant,
          Workshop *assignedWorkshop, State *claimState,
          string dateSubmitted = "", float estimatedDamage = 0)
        : claimID(claimID), relatedPolicy(relatedPolicy), description(description),
          claimant(claimant), assignedWorkshop(assignedWorkshop), claimState(claimState),
          dateSubmitted(dateSubmitted), estimatedDamage(estimatedDamage)
    {
        if (claimID >= idCounter) idCounter = claimID + 1;
    }

    Claim(policy *relatedPolicy, string description, Customer *claimant,
          Workshop *assignedWorkshop, State *claimState,
          string dateSubmitted = "", float estimatedDamage = 0)
        : claimID(idCounter++), relatedPolicy(relatedPolicy), description(description),
          claimant(claimant), assignedWorkshop(assignedWorkshop), claimState(claimState),
          dateSubmitted(dateSubmitted), estimatedDamage(estimatedDamage) {}

    ~Claim() { delete claimState; }

    int getClaimID() const { return claimID; }
    policy *getPolicy() const { return relatedPolicy; }
    string getDescription() const { return description; }
    Customer *getClaimant() const { return claimant; }
    Workshop *getWorkshop() const { return assignedWorkshop; }
    State *getState() const { return claimState; }
    string getDate() const { return dateSubmitted; }
    float getDamage() const { return estimatedDamage; }

    void setState(State *s)
    {
        delete claimState;
        claimState = s;
    }

    void setWorkshop(Workshop *w) { assignedWorkshop = w; }

    string serialize() const
    {
        int polID  = relatedPolicy ? relatedPolicy->getPolicyID() : -1;
        int custID = claimant ? claimant->getId() : -1;
        int wsID   = assignedWorkshop ? assignedWorkshop->getId() : -1;
        return to_string(claimID) + "|" + to_string(polID) + "|" + description + "|" +
               to_string(custID) + "|" + to_string(wsID) + "|" +
               claimState->getStateName() + "|" + dateSubmitted + "|" + to_string(estimatedDamage);
    }

    void display() const
    {
        cout << "  Claim ID     : " << claimID << "\n"
             << "  Description  : " << description << "\n"
             << "  Status       : " << claimState->getStateName() << "\n"
             << "  Date         : " << dateSubmitted << "\n"
             << "  Est. Damage  : " << estimatedDamage << "\n"
             << "  Workshop     : " << (assignedWorkshop ? assignedWorkshop->getName() : "Not Assigned") << "\n";
    }
};

class Report
{
private:
    int reportID;
    Claim *relatedClaim;
    string content;
    Surveyor *author;
    Manager *reviewer;
    string dateCreated;
    bool approved;
    static int idCounter;

public:
    Report(int reportID, Claim *relatedClaim, string content, Surveyor *author,
           Manager *reviewer, string dateCreated = "", bool approved = false)
        : reportID(reportID), relatedClaim(relatedClaim), content(content),
          author(author), reviewer(reviewer), dateCreated(dateCreated), approved(approved)
    {
        if (reportID >= idCounter) idCounter = reportID + 1;
    }

    Report(Claim *relatedClaim, string content, Surveyor *author,
           Manager *reviewer, string dateCreated = "", bool approved = false)
        : reportID(idCounter++), relatedClaim(relatedClaim), content(content),
          author(author), reviewer(reviewer), dateCreated(dateCreated), approved(approved) {}

    int getReportID() const { return reportID; }
    Claim *getClaim() const { return relatedClaim; }
    string getContent() const { return content; }
    Surveyor *getAuthor() const { return author; }
    Manager *getReviewer() const { return reviewer; }
    string getDate() const { return dateCreated; }
    bool isApproved() const { return approved; }
    void approve() { approved = true; }

    string serialize() const
    {
        int claimID    = relatedClaim ? relatedClaim->getClaimID() : -1;
        int authorID   = author ? author->getId() : -1;
        int reviewerID = reviewer ? reviewer->getId() : -1;
        return to_string(reportID) + "|" + to_string(claimID) + "|" + content + "|" +
               to_string(authorID) + "|" + to_string(reviewerID) + "|" +
               dateCreated + "|" + (approved ? "1" : "0");
    }

    void display() const
    {
        cout << "  Report ID   : " << reportID << "\n"
             << "  Date        : " << dateCreated << "\n"
             << "  Content     : " << content << "\n"
             << "  Approved    : " << (approved ? "Yes" : "No") << "\n"
             << "  Claim ID    : " << (relatedClaim ? to_string(relatedClaim->getClaimID()) : "N/A") << "\n";
    }
};

int Workshop::idCounter  = 1;
int Employee::idCounter  = 1;
int Customer::idCounter  = 1;
int policy::idCounter    = 1;
int Claim::idCounter     = 1;
int Report::idCounter    = 1;

// ─────────────────────────────────────────────────────────────
//  Seed default accounts into employees.txt on first run
// ─────────────────────────────────────────────────────────────
void seedDefaultAccounts()
{
    const string EMP_FILE = "employees.txt";
    if (FileManager::fileExists(EMP_FILE) && !FileManager::readLines(EMP_FILE).empty())
        return; // already seeded

    // Format: id|name|password|role|salary[|region for salesperson]
    vector<string> defaults = {
        "1|admin|admin123|manager|75000.000000",
        "2|surveyor1|survey123|surveyor|50000.000000",
        "3|sales1|sales123|salesperson|45000.000000|Lahore"
    };
    FileManager::overwriteFile(EMP_FILE, defaults);
}

class BusinessLayer
{
private:
    vector<Customer *>    customers;
    vector<Manager *>     managers;
    vector<Surveyor *>    surveyors;
    vector<Salesperson *> salespersons;
    vector<Workshop *>    workshops;
    vector<policy *>      policies;
    vector<Claim *>       claims;
    vector<Report *>      reports;

    const string CUSTOMERS_FILE    = "customers.txt";
    const string EMPLOYEES_FILE    = "employees.txt";
    const string WORKSHOPS_FILE    = "workshops.txt";
    const string POLICIES_FILE     = "policies.txt";
    const string CLAIMS_FILE       = "claims.txt";
    const string REPORTS_FILE      = "reports.txt";

public:
    BusinessLayer() { loadAll(); }
    ~BusinessLayer() { saveAll(); }

    void loadAll()
    {
        loadCustomers();
        loadEmployees();
        loadWorkshops();
        loadPolicies();
        loadClaims();
        loadReports();
    }

    void saveAll()
    {
        saveCustomers();
        saveEmployees();
        saveWorkshops();
        savePolicies();
        saveClaims();
        saveReports();
    }

    void loadCustomers()
    {
        auto lines = FileManager::readLines(CUSTOMERS_FILE);
        for (auto &line : lines)
        {
            int id        = stoi(FileManager::getField(line, 0));
            string name   = FileManager::getField(line, 1);
            string passwd = FileManager::getField(line, 2);
            customers.push_back(new Customer(id, name, passwd));
        }
    }

    void saveCustomers()
    {
        vector<string> lines;
        for (auto c : customers) lines.push_back(c->serialize());
        FileManager::overwriteFile(CUSTOMERS_FILE, lines);
    }

    void loadEmployees()
    {
        auto lines = FileManager::readLines(EMPLOYEES_FILE);
        for (auto &line : lines)
        {
            int id        = stoi(FileManager::getField(line, 0));
            string name   = FileManager::getField(line, 1);
            string passwd = FileManager::getField(line, 2);
            string role   = FileManager::getField(line, 3);
            float salary  = stof(FileManager::getField(line, 4));

            if (role == "manager")
                managers.push_back(new Manager(id, name, passwd, salary));
            else if (role == "surveyor")
                surveyors.push_back(new Surveyor(id, name, passwd, salary));
            else if (role == "salesperson")
            {
                string region = FileManager::getField(line, 5);
                salespersons.push_back(new Salesperson(id, name, passwd, region, salary));
            }
        }
    }

    void saveEmployees()
    {
        vector<string> lines;
        for (auto m : managers)
            lines.push_back(m->Employee::serialize());
        for (auto s : surveyors)
            lines.push_back(s->Employee::serialize());
        for (auto sp : salespersons)
            lines.push_back(sp->serialize());
        FileManager::overwriteFile(EMPLOYEES_FILE, lines);
    }

    void loadWorkshops()
    {
        auto lines = FileManager::readLines(WORKSHOPS_FILE);
        for (auto &line : lines)
            workshops.push_back(new Workshop(Workshop::deserialize(line)));
    }

    void saveWorkshops()
    {
        vector<string> lines;
        for (auto w : workshops) lines.push_back(w->serialize());
        FileManager::overwriteFile(WORKSHOPS_FILE, lines);
    }

    void loadPolicies()
    {
        auto lines = FileManager::readLines(POLICIES_FILE);
        for (auto &line : lines)
        {
            int polID = stoi(FileManager::getField(line, 0));

            string vLine = FileManager::getField(line, 1) + "|" +
                           FileManager::getField(line, 2) + "|" +
                           FileManager::getField(line, 3) + "|" +
                           FileManager::getField(line, 4) + "|" +
                           FileManager::getField(line, 5) + "|" +
                           FileManager::getField(line, 6);
            vehicle v = vehicle::deserialize(vLine);

            int spID   = stoi(FileManager::getField(line, 7));
            int custID = stoi(FileManager::getField(line, 8));
            string sd  = FileManager::getField(line, 9);
            string ed  = FileManager::getField(line, 10);
            float prem = stof(FileManager::getField(line, 11));

            Salesperson *sp = findSalesperson(spID);
            Customer *cust  = findCustomer(custID);

            policies.push_back(new policy(polID, v, sp, cust, sd, ed, prem));
            if (cust) cust->addPolicy(policies.back());
        }
    }

    void savePolicies()
    {
        vector<string> lines;
        for (auto p : policies) lines.push_back(p->serialize());
        FileManager::overwriteFile(POLICIES_FILE, lines);
    }

    void loadClaims()
    {
        auto lines = FileManager::readLines(CLAIMS_FILE);
        for (auto &line : lines)
        {
            int cid     = stoi(FileManager::getField(line, 0));
            int polID   = stoi(FileManager::getField(line, 1));
            string desc = FileManager::getField(line, 2);
            int custID  = stoi(FileManager::getField(line, 3));
            int wsID    = stoi(FileManager::getField(line, 4));
            string st   = FileManager::getField(line, 5);
            string date = FileManager::getField(line, 6);
            float dmg   = stof(FileManager::getField(line, 7));

            policy   *pol  = findPolicy(polID);
            Customer *cust = findCustomer(custID);
            Workshop *ws   = findWorkshop(wsID);
            State    *s    = stateFromString(st);

            claims.push_back(new Claim(cid, pol, desc, cust, ws, s, date, dmg));
        }
    }

    void saveClaims()
    {
        vector<string> lines;
        for (auto c : claims) lines.push_back(c->serialize());
        FileManager::overwriteFile(CLAIMS_FILE, lines);
    }

    void loadReports()
    {
        auto lines = FileManager::readLines(REPORTS_FILE);
        for (auto &line : lines)
        {
            int rid      = stoi(FileManager::getField(line, 0));
            int claimID  = stoi(FileManager::getField(line, 1));
            string cont  = FileManager::getField(line, 2);
            int authID   = stoi(FileManager::getField(line, 3));
            int revID    = stoi(FileManager::getField(line, 4));
            string date  = FileManager::getField(line, 5);
            bool appr    = FileManager::getField(line, 6) == "1";

            Claim    *cl  = findClaim(claimID);
            Surveyor *sur = findSurveyor(authID);
            Manager  *mgr = findManager(revID);

            reports.push_back(new Report(rid, cl, cont, sur, mgr, date, appr));
        }
    }

    void saveReports()
    {
        vector<string> lines;
        for (auto r : reports) lines.push_back(r->serialize());
        FileManager::overwriteFile(REPORTS_FILE, lines);
    }

    Customer    *findCustomer(int id)    { for (auto c : customers)    if (c->getId() == id) return c; return nullptr; }
    Manager     *findManager(int id)     { for (auto m : managers)     if (m->getId() == id) return m; return nullptr; }
    Surveyor    *findSurveyor(int id)    { for (auto s : surveyors)    if (s->getId() == id) return s; return nullptr; }
    Salesperson *findSalesperson(int id) { for (auto s : salespersons) if (s->getId() == id) return s; return nullptr; }
    Workshop    *findWorkshop(int id)    { for (auto w : workshops)    if (w->getId() == id) return w; return nullptr; }
    policy      *findPolicy(int id)      { for (auto p : policies)     if (p->getPolicyID() == id) return p; return nullptr; }
    Claim       *findClaim(int id)       { for (auto c : claims)       if (c->getClaimID() == id) return c; return nullptr; }

    User *login(const string &name, const string &passwd)
    {
        for (auto c : customers)     if (c->getName() == name && c->getPassword() == passwd) return c;
        for (auto m : managers)      if (m->getName() == name && m->getPassword() == passwd) return m;
        for (auto s : surveyors)     if (s->getName() == name && s->getPassword() == passwd) return s;
        for (auto sp : salespersons) if (sp->getName() == name && sp->getPassword() == passwd) return sp;
        return nullptr;
    }

    Customer *registerCustomer(const string &name, const string &passwd)
    {
        Customer *c = new Customer(name, passwd);
        customers.push_back(c);
        return c;
    }

    policy *purchasePolicy(Customer *cust, vehicle v, Salesperson *sp,
                           string start, string end, float premium)
    {
        policy *p = new policy(v, sp, cust, start, end, premium);
        policies.push_back(p);
        cust->addPolicy(p);
        return p;
    }

    Claim *fileClaim(Customer *cust, policy *pol, string desc,
                     Workshop *ws, string date, float damage)
    {
        State *s = new pendingClaim();
        Claim *c = new Claim(pol, desc, cust, ws, s, date, damage);
        claims.push_back(c);
        return c;
    }

    void viewCustomerPolicies(Customer *cust)
    {
        auto &pols = cust->getPolicies();
        if (pols.empty()) { cout << "  No policies found.\n"; return; }
        for (auto p : pols) p->display();
    }

    void viewCustomerClaims(Customer *cust)
    {
        bool found = false;
        for (auto c : claims)
            if (c->getClaimant() && c->getClaimant()->getId() == cust->getId())
            { c->display(); found = true; }
        if (!found) cout << "  No claims found.\n";
    }

    vector<Customer *> &getCustomers() { return customers; }
    vector<policy *>   &getPolicies()  { return policies; }

    void listNewCustomersThisMonth(const string &month)
    {
        cout << "  Customers with policies starting in " << month << ":\n";
        bool found = false;
        for (auto p : policies)
            if (p->getStartDate().substr(0, 7) == month)
            {
                Customer *c = p->getPolicyHolder();
                if (c) { cout << "    - " << c->getName() << " (ID:" << c->getId() << ")\n"; found = true; }
            }
        if (!found) cout << "  None found.\n";
    }

    vector<Claim *> getPendingClaims()
    {
        vector<Claim *> res;
        for (auto c : claims)
            if (c->getState()->getStateName() == "Pending") res.push_back(c);
        return res;
    }

    Report *submitInspectionReport(Surveyor *sur, Claim *clm, string content, string date)
    {
        Report *r = new Report(clm, content, sur, nullptr, date);
        reports.push_back(r);
        return r;
    }

    void approveClaim(Manager *mgr, Claim *clm, Report *rep)
    {
        clm->setState(new acceptedClaim());
        if (rep) rep->approve();
    }

    void rejectClaim(Manager *mgr, Claim *clm)
    {
        clm->setState(new rejectedClaim());
    }

    vector<Report *> getReportsForClaim(int claimID)
    {
        vector<Report *> res;
        for (auto r : reports)
            if (r->getClaim() && r->getClaim()->getClaimID() == claimID) res.push_back(r);
        return res;
    }

    vector<Claim *> getAllClaims() { return claims; }
    vector<Report *> getAllReports() { return reports; }
    vector<Workshop *> &getWorkshops() { return workshops; }
    vector<Manager *>  &getManagers()  { return managers; }
    vector<Surveyor *> &getSurveyors() { return surveyors; }
    vector<Salesperson *> &getSalespersons() { return salespersons; }

    Workshop *addWorkshop(string name, string location)
    {
        Workshop *w = new Workshop(name, location);
        workshops.push_back(w);
        return w;
    }

    Manager *addManager(string name, string passwd, float salary)
    {
        Manager *m = new Manager(name, passwd, salary);
        managers.push_back(m);
        return m;
    }

    Surveyor *addSurveyor(string name, string passwd, float salary)
    {
        Surveyor *s = new Surveyor(name, passwd, salary);
        surveyors.push_back(s);
        return s;
    }

    Salesperson *addSalesperson(string name, string passwd, string region, float salary)
    {
        Salesperson *sp = new Salesperson(name, passwd, region, salary);
        salespersons.push_back(sp);
        return sp;
    }

    void viewAllCustomerClaims(int customerID)
    {
        bool found = false;
        for (auto c : claims)
            if (c->getClaimant() && c->getClaimant()->getId() == customerID)
            { c->display(); found = true; }
        if (!found) cout << "  No claims found for customer ID " << customerID << ".\n";
    }
};

void clearScreen()   { cout << "\033[2J\033[H"; }
void setColor(int c) { cout << "\033[" << c << "m"; }
void resetColor()    { cout << "\033[0m"; }
void bold()          { cout << "\033[1m"; }

void printHeader(const string &title, const string &subtitle, int colorCode)
{
    clearScreen();
    setColor(colorCode); bold();
    cout << "\n";
    cout << "  ╔══════════════════════════════════════════════╗\n";
    cout << "  ║   VIBE RIDERS INSURANCE                      ║\n";
    cout << "  ╚══════════════════════════════════════════════╝\n";
    resetColor();
    setColor(colorCode);
    cout << "\n  ▶  " << title << "\n";
    resetColor();
    if (!subtitle.empty())
    {
        cout << "  ";
        setColor(90);
        cout << subtitle;
        resetColor();
        cout << "\n";
    }
    cout << "\n";
}

void printMenu(const vector<string> &items, int colorCode)
{
    setColor(colorCode);
    cout << "  ┌─────────────────────────────────────────┐\n";
    for (int i = 0; i < (int)items.size(); i++)
    {
        cout << "  │  ";
        resetColor();
        bold();
        cout << "[" << (i + 1) << "]";
        resetColor();
        cout << "  " << items[i];
        int pad = 38 - (int)items[i].size();
        for (int j = 0; j < pad; j++) cout << " ";
        setColor(colorCode);
        cout << "│\n";
    }
    cout << "  └─────────────────────────────────────────┘\n";
    resetColor();
}

void printSuccess(const string &msg)
{
    cout << "\n  ";
    setColor(32); bold();
    cout << "✔  " << msg;
    resetColor();
    cout << "\n";
}

void printError(const string &msg)
{
    cout << "\n  ";
    setColor(31); bold();
    cout << "✖  " << msg;
    resetColor();
    cout << "\n";
}

void printInfo(const string &msg)
{
    cout << "\n  ";
    setColor(36);
    cout << "ℹ  " << msg;
    resetColor();
    cout << "\n";
}

void printSectionBar(const string &title)
{
    cout << "\n  ";
    setColor(33); bold();
    cout << "── " << title << " ";
    resetColor();
    setColor(33);
    cout << string(max(0, 40 - (int)title.size()), '─');
    resetColor();
    cout << "\n\n";
}


class UI
{
    BusinessLayer &bl;
    User *currentUser;

    string getInput(const string &prompt)
    {
        cout << "  " << prompt;
        setColor(97);
        string s;
        getline(cin, s);
        resetColor();
        return s;
    }

    int getInt(const string &prompt)
    {
        cout << "  " << prompt;
        setColor(97);
        int v; cin >> v; cin.ignore();
        resetColor();
        return v;
    }

    float getFloat(const string &prompt)
    {
        cout << "  " << prompt;
        setColor(97);
        float v; cin >> v; cin.ignore();
        resetColor();
        return v;
    }

public:
    UI(BusinessLayer &b) : bl(b), currentUser(nullptr) {}

    void run()
    {
        while (true)
        {
            printHeader("MAIN PORTAL", "Vehicle Insurance Management System", 36);
            printMenu({"Login to your account", "Register as new Customer", "Exit"}, 36);
            int choice = getInt("Choice: ");

            if (choice == 1) loginMenu();
            else if (choice == 2) registerCustomer();
            else if (choice != 3) { printError("Invalid choice. Please try again."); cout << "\n  Press Enter to continue..."; cin.ignore(); }
            else { clearScreen(); break; }
        }
    }

    void loginMenu()
    {
        printHeader("LOGIN", "Enter your credentials to continue", 36);
        string name   = getInput("Username : ");
        string passwd = getInput("Password : ");
        currentUser = bl.login(name, passwd);
        if (!currentUser) { printError("Invalid username or password."); cout << "\n  Press Enter to continue..."; cin.ignore(); return; }

        string role = currentUser->getRole();

        if (role == "customer")         customerMenu((Customer *)currentUser);
        else if (role == "manager")     managerMenu((Manager *)currentUser);
        else if (role == "surveyor")    surveyorMenu((Surveyor *)currentUser);
        else if (role == "salesperson") salespersonMenu((Salesperson *)currentUser);
    }

    void registerCustomer()
    {
        printHeader("REGISTER", "Create your customer account", 32);
        string name   = getInput("Full Name : ");
        string passwd = getInput("Password  : ");
        Customer *c = bl.registerCustomer(name, passwd);
        printSuccess("Account created! Your Customer ID is " + to_string(c->getId()));
        bl.saveAll();
        cout << "\n  Press Enter to continue...";
        cin.ignore();
    }

    void customerMenu(Customer *cust)
    {
        while (true)
        {
            printHeader("CUSTOMER PORTAL", "Welcome back, " + cust->getName(), 32);
            printMenu({
                "View My Policies",
                "Purchase a New Policy",
                "File a Claim",
                "View My Claims",
                "Logout"
            }, 32);
            int c = getInt("Choice: ");

            if (c == 1)
            {
                printHeader("MY POLICIES", "All active policies under your account", 32);
                bl.viewCustomerPolicies(cust);
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 2) purchasePolicy(cust);
            else if (c == 3) fileClaim(cust);
            else if (c == 4)
            {
                printHeader("MY CLAIMS", "All claims filed by you", 32);
                bl.viewCustomerClaims(cust);
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else break;
        }
    }

    void purchasePolicy(Customer *cust)
    {
        printHeader("PURCHASE POLICY", "Set up a new vehicle insurance policy", 32);

        printSectionBar("Available Salespersons");
        auto &sps = bl.getSalespersons();
        if (sps.empty()) { printError("No salespersons registered yet. Contact a manager."); cin.ignore(); return; }
        for (auto sp : sps)
            cout << "  [" << sp->getId() << "]  " << sp->getName() << "  (" << sp->getRegion() << ")\n";

        int spID = getInt("\nSelect Salesperson ID: ");
        Salesperson *sp = bl.findSalesperson(spID);
        if (!sp) { printError("Salesperson not found."); cin.ignore(); return; }

        printSectionBar("Vehicle Details");
        int    vid   = getInt("Vehicle ID   : ");
        string make  = getInput("Make         : ");
        string model = getInput("Model        : ");
        int    year  = getInt("Year         : ");
        string color = getInput("Color        : ");
        string type  = getInput("Type         : ");
        vehicle v(vid, make, model, year, color, type);

        printSectionBar("Policy Terms");
        string start = getInput("Start Date (YYYY-MM-DD): ");
        string end   = getInput("End Date   (YYYY-MM-DD): ");
        float prem   = getFloat("Premium Amount         : ");

        policy *p = bl.purchasePolicy(cust, v, sp, start, end, prem);
        printSuccess("Policy created! Policy ID: " + to_string(p->getPolicyID()));
        bl.saveAll();
        cout << "\n  Press Enter to continue..."; cin.ignore();
    }

    void fileClaim(Customer *cust)
    {
        printHeader("FILE A CLAIM", "Submit a new insurance claim", 32);

        auto &pols = cust->getPolicies();
        if (pols.empty()) { printError("You have no policies to claim against."); cin.ignore(); return; }

        printSectionBar("Your Policies");
        for (auto p : pols)
            cout << "  [" << p->getPolicyID() << "]  Policy — Premium: " << p->getPremium() << "\n";

        int pid = getInt("\nSelect Policy ID: ");
        policy *pol = bl.findPolicy(pid);
        if (!pol) { printError("Policy not found."); cin.ignore(); return; }

        printSectionBar("Registered Workshops");
        auto &ws_list = bl.getWorkshops();
        if (ws_list.empty()) { printError("No workshops registered yet. Contact a manager."); cin.ignore(); return; }
        for (auto w : ws_list)
            cout << "  [" << w->getId() << "]  " << w->getName() << "  —  " << w->getLocation() << "\n";

        int wsID = getInt("\nSelect Workshop ID: ");
        Workshop *ws = bl.findWorkshop(wsID);
        if (!ws) { printError("Workshop not found."); cin.ignore(); return; }

        printSectionBar("Incident Details");
        string desc  = getInput("Describe the incident  : ");
        string date  = getInput("Date (YYYY-MM-DD)      : ");
        float damage = getFloat("Estimated Damage (PKR) : ");

        Claim *cl = bl.fileClaim(cust, pol, desc, ws, date, damage);
        printSuccess("Claim filed successfully! Claim ID: " + to_string(cl->getClaimID()));
        bl.saveAll();
        cout << "\n  Press Enter to continue..."; cin.ignore();
    }

    void salespersonMenu(Salesperson *sp)
    {
        while (true)
        {
            printHeader("SALESPERSON PORTAL", "Welcome, " + sp->getName() + "  |  Region: " + sp->getRegion(), 33);
            printMenu({
                "View All Customers",
                "View New Customers This Month",
                "View All Policies",
                "Logout"
            }, 33);
            int c = getInt("Choice: ");

            if (c == 1)
            {
                printHeader("ALL CUSTOMERS", "Full customer directory", 33);
                for (auto cust : bl.getCustomers())
                    cout << "  [" << cust->getId() << "]  " << cust->getName() << "\n";
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 2)
            {
                printHeader("NEW CUSTOMERS", "Filter by policy start month", 33);
                string month = getInput("Enter month (YYYY-MM): ");
                bl.listNewCustomersThisMonth(month);
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 3)
            {
                printHeader("ALL POLICIES", "System-wide policy registry", 33);
                for (auto p : bl.getPolicies()) p->display();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else break;
        }
    }

    void surveyorMenu(Surveyor *sur)
    {
        while (true)
        {
            printHeader("SURVEYOR PORTAL", "Welcome, " + sur->getName(), 35);
            printMenu({
                "View Pending Claims",
                "Submit Inspection Report",
                "Logout"
            }, 35);
            int c = getInt("Choice: ");

            if (c == 1)
            {
                printHeader("PENDING CLAIMS", "Claims awaiting inspection", 35);
                auto pending = bl.getPendingClaims();
                if (pending.empty()) { printInfo("No pending claims at this time."); }
                else for (auto cl : pending) cl->display();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 2)
            {
                printHeader("SUBMIT REPORT", "File an inspection report for a claim", 35);
                int cid = getInt("Claim ID: ");
                Claim *cl = bl.findClaim(cid);
                if (!cl) { printError("Claim not found."); cin.ignore(); continue; }
                string content = getInput("Report content     : ");
                string date    = getInput("Date (YYYY-MM-DD)  : ");
                Report *r = bl.submitInspectionReport(sur, cl, content, date);
                printSuccess("Inspection report submitted! Report ID: " + to_string(r->getReportID()));
                bl.saveAll();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else break;
        }
    }

    void managerMenu(Manager *mgr)
    {
        while (true)
        {
            printHeader("MANAGER PORTAL", "Welcome, " + mgr->getName() + "  |  Full System Access", 31);
            printMenu({
                "View All Claims",
                "View Pending Claims",
                "Review & Approve / Reject Claim",
                "View Customer Claims History",
                "View All Inspection Reports",
                "New Customers This Month",
                "Add Workshop",
                "Add Employee",
                "Logout"
            }, 31);
            int c = getInt("Choice: ");

            if (c == 1)
            {
                printHeader("ALL CLAIMS", "Complete claims registry", 31);
                for (auto cl : bl.getAllClaims()) cl->display();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 2)
            {
                printHeader("PENDING CLAIMS", "Claims awaiting decision", 31);
                auto pending = bl.getPendingClaims();
                if (pending.empty()) { printInfo("No pending claims."); }
                else for (auto cl : pending) cl->display();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 3)
            {
                printHeader("REVIEW CLAIM", "Approve or reject a claim", 31);
                int cid = getInt("Claim ID: ");
                Claim *cl = bl.findClaim(cid);
                if (!cl) { printError("Claim not found."); cin.ignore(); continue; }

                printSectionBar("Inspection Reports for Claim #" + to_string(cid));
                auto reps = bl.getReportsForClaim(cid);
                if (reps.empty()) printInfo("No inspection reports found for this claim.");
                else for (auto r : reps) r->display();

                cout << "\n";
                printMenu({"Approve Claim", "Reject Claim", "Cancel"}, 31);
                int dec = getInt("Decision: ");
                if (dec == 1)
                {
                    Report *rep = reps.empty() ? nullptr : reps[0];
                    bl.approveClaim(mgr, cl, rep);
                    printSuccess("Claim #" + to_string(cid) + " has been APPROVED.");
                }
                else if (dec == 2)
                {
                    bl.rejectClaim(mgr, cl);
                    printError("Claim #" + to_string(cid) + " has been REJECTED.");
                }
                bl.saveAll();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 4)
            {
                printHeader("CUSTOMER CLAIM HISTORY", "View all claims for a specific customer", 31);
                int custID = getInt("Customer ID: ");
                bl.viewAllCustomerClaims(custID);
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 5)
            {
                printHeader("ALL REPORTS", "System-wide inspection reports", 31);
                for (auto r : bl.getAllReports()) r->display();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 6)
            {
                printHeader("NEW CUSTOMERS THIS MONTH", "Filter by policy start month", 31);
                string month = getInput("Enter month (YYYY-MM): ");
                bl.listNewCustomersThisMonth(month);
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 7)
            {
                printHeader("ADD WORKSHOP", "Register a new repair workshop", 31);
                string name = getInput("Workshop Name     : ");
                string loc  = getInput("Workshop Location : ");
                Workshop *w = bl.addWorkshop(name, loc);
                printSuccess("Workshop registered! ID: " + to_string(w->getId()));
                bl.saveAll();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else if (c == 8)
            {
                printHeader("ADD EMPLOYEE", "Register a new employee account", 31);
                printMenu({"Add Manager", "Add Surveyor", "Add Salesperson"}, 31);
                int type   = getInt("Employee Type: ");
                string nm  = getInput("Full Name  : ");
                string pw  = getInput("Password   : ");
                float sal  = getFloat("Salary     : ");
                if (type == 1) { bl.addManager(nm, pw, sal); printSuccess("Manager account created."); }
                else if (type == 2) { bl.addSurveyor(nm, pw, sal); printSuccess("Surveyor account created."); }
                else if (type == 3)
                {
                    string reg = getInput("Region     : ");
                    bl.addSalesperson(nm, pw, reg, sal);
                    printSuccess("Salesperson account created.");
                }
                bl.saveAll();
                cout << "\n  Press Enter to continue..."; cin.ignore();
            }
            else break;
        }
    }
};

class VibeRiders
{
private:
    static VibeRiders *ptr;

    VibeRiders()
    {
        clearScreen();
        setColor(36); bold();
        cout << "\n\n";
        cout << "  ╔══════════════════════════════════════════════╗\n";
        cout << "  ║                                              ║\n";
        cout << "  ║        VIBE RIDERS INSURANCE                 ║\n";
        cout << "  ║        Vehicle Insurance Platform            ║\n";
        cout << "  ║                                              ║\n";
        cout << "  ╚══════════════════════════════════════════════╝\n";
        resetColor();
        cout << "\n\n";
    }

public:
    static VibeRiders *getInstance()
    {
        if (ptr == nullptr)
            ptr = new VibeRiders();
        return ptr;
    }

    void start()
    {
        BusinessLayer bl;
        UI ui(bl);
        ui.run();
    }
};

VibeRiders *VibeRiders::ptr = nullptr;

int main()
{
    VibeRiders *vibeRiders = VibeRiders::getInstance();
    vibeRiders->start();
    return 0;
}