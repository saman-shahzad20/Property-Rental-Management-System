#include <iostream>
#include <string>
#include<fstream>
using namespace std;

struct Property
{
    int id;
    string type;
    string location;
    double rent;
    string status;
    string tenantName;
};

Property properties[100];
int totalProperties = 0;
void saveData()
{
    ofstream file("properties.txt");

    for (int i = 0; i < totalProperties; i++)
    {
        file << properties[i].id << endl;
        file << properties[i].type << endl;
        file << properties[i].location << endl;
        file << properties[i].rent << endl;
        file << properties[i].status << endl;
        file << properties[i].tenantName << endl;
    }

    file.close();
}

void loadData()
{
    ifstream file("properties.txt");

    while (totalProperties < 100 &&
           file >> properties[totalProperties].id)
    {
        file.ignore();

        getline(file, properties[totalProperties].type);
        getline(file, properties[totalProperties].location);

        file >> properties[totalProperties].rent;
        file.ignore();

        getline(file, properties[totalProperties].status);
        getline(file, properties[totalProperties].tenantName);

        if (!file)
            break;

        totalProperties++;
    }

    file.close();
}

void addProperty()
{
    cout << "\n--- Add New Property ---\n";

    cout << "Enter Property ID: ";
    cin >> properties[totalProperties].id;
    cin.ignore();

    cout << "Enter Property Type: ";
    getline(cin, properties[totalProperties].type);

    cout << "Enter Location: ";
    getline(cin, properties[totalProperties].location);

    cout << "Enter Monthly Rent: ";
    cin >> properties[totalProperties].rent;

    properties[totalProperties].status = "Available";
    properties[totalProperties].tenantName = "None";

    totalProperties++;
    saveData();

    cout << "\nProperty Added Successfully!\n";
}

void viewProperties()
{
    cout << "\n--- All Properties ---\n";

    if (totalProperties == 0)
    {
        cout << "No properties available.\n";
        return;
    }

    for (int i = 0; i < totalProperties; i++)
    {
        cout << "\nProperty ID: " << properties[i].id;
        cout << "\nType: " << properties[i].type;
        cout << "\nLocation: " << properties[i].location;
        cout << "\nMonthly Rent: " << properties[i].rent;
        cout << "\nStatus: " << properties[i].status;
        cout << "\nTenant: " << properties[i].tenantName;
        cout << "\n----------------------\n";
    }
}

void searchProperty()
{
    int id;
    cout << "\nEnter Property ID: ";
    cin >> id;

    for (int i = 0; i < totalProperties; i++)
    {
        if (properties[i].id == id)
        {
            cout << "\nProperty Found!\n";
            cout << "Type: " << properties[i].type << endl;
            cout << "Location: " << properties[i].location << endl;
            cout << "Rent: " << properties[i].rent << endl;
            cout << "Status: " << properties[i].status << endl;
            return;
        }
    }

    cout << "\nProperty Not Found!\n";
}

void rentProperty()
{
    int id;
    cout << "\nEnter Property ID to Rent: ";
    cin >> id;

    for (int i = 0; i < totalProperties; i++)
    {
        if (properties[i].id == id)
        {
            if (properties[i].status == "Available")
            {
                cin.ignore();

                cout << "Enter Tenant Name: ";
                getline(cin, properties[i].tenantName);

                properties[i].status = "Rented";
                saveData();

                cout << "\nProperty Rented Successfully!\n";
            }
            else
            {
                cout << "\nProperty is Already Rented!\n";
            }
            return;
        }
    }

    cout << "\nProperty Not Found!\n";
}

void viewTenants()
{
    cout << "\n--- Tenant Details ---\n";

    bool found = false;

    for (int i = 0; i < totalProperties; i++)
    {
        if (properties[i].status == "Rented")
        {
            cout << "\nProperty ID: " << properties[i].id;
            cout << "\nTenant Name: " << properties[i].tenantName;
            cout << "\n----------------------\n";
            found = true;
        }
    }

    if (!found)
        cout << "No tenants found.\n";
}

void returnProperty()
{
    int id;
    cout << "\nEnter Property ID to Return: ";
    cin >> id;

    for (int i = 0; i < totalProperties; i++)
    {
        if (properties[i].id == id)
        {
            if (properties[i].status == "Rented")
            {
                properties[i].status = "Available";
                properties[i].tenantName = "None";
                saveData();

                cout << "\nProperty Returned Successfully!\n";
            }
            else
            {
                cout << "\nProperty is Already Available!\n";
            }
            return;
        }
    }

    cout << "\nProperty Not Found!\n";
}

int main()
{
    int choice;
    loadData();

    do
    {
        cout << "\n==============================";
        cout << "\n PROPERTY RENTAL MANAGEMENT";
        cout << "\n==============================";
        cout << "\n1. Add Property";
        cout << "\n2. View All Properties";
        cout << "\n3. Search Property";
        cout << "\n4. Rent Property";
        cout << "\n5. View Tenant Details";
        cout << "\n6. Return Property";
        cout << "\n7. Exit";
        cout << "\nEnter Your Choice: ";

        cin >> choice;

        switch (choice)
        {
            case 1:
                addProperty();
                break;

            case 2:
                viewProperties();
                break;

            case 3:
                searchProperty();
                break;

            case 4:
                rentProperty();
                break;

            case 5:
                viewTenants();
                break;

            case 6:
                returnProperty();
                break;

            case 7:
                cout << "\nThank You!\n";
                break;

            default:
                cout << "\nInvalid Choice!\n";
        }

    } while (choice != 7);

    return 0;
}