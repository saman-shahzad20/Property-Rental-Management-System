const SERVER = "http://localhost:8080";

// Show messages safely
function showMessage(elementId, message) {
    document.getElementById(elementId).textContent = message;
}

// Send requests to C++ server
async function getData(route) {
    const response = await fetch(SERVER + route);
    const data = await response.json();

    if (!response.ok) {
        throw new Error(data.message || "Request failed");
    }

    return data;
}

async function sendData(route, values) {
    const response = await fetch(SERVER + route, {
        method: "POST",
        headers: {
            "Content-Type": "application/x-www-form-urlencoded"
        },
        body: new URLSearchParams(values)
    });

    const data = await response.json();

    if (!response.ok) {
        throw new Error(data.message || "Request failed");
    }

    return data;
}

// Select an image for each property type
function getPropertyImage(type) {
    const images = {
        "House": "images/house.jpg",
        "Apartment": "images/apartment.jpg",
        "Shop": "images/shop.jpg",
        "Office": "images/dashboard.jpeg"
    };

    return images[type] || "images/dashboard.jpeg";
}

// Display all property cards
function displayProperties(properties) {
    const grid = document.getElementById("propertyGrid");

    if (properties.length === 0) {
        grid.innerHTML = "<p>No properties available.</p>";
        return;
    }

    grid.innerHTML = properties.map(property => `
        <div class="property-card">

            <img src="${getPropertyImage(property.type)}"
                 class="property-photo"
                 alt="${property.type}">

            <div class="property-info">

                <h3>${escapeHTML(property.type)}</h3>

                <p>Location: ${escapeHTML(property.location)}</p>

                <p>Property ID: ${property.id}</p>

                <h4>Monthly Rent: PKR ${Number(property.rent).toLocaleString("en-PK")}</h4>

                <span class="${property.status === "Available" ? "available" : "rented"}">
                    ${escapeHTML(property.status)}
                </span>

            </div>
        </div>
    `).join("");
}

// Protect displayed text
function escapeHTML(value) {
    return String(value).replace(/[&<>"']/g, character => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#39;"
    })[character]);
}

// Update dashboard and website records
async function refreshData() {
    try {
        const properties = await getData("/properties");
        const stats = await getData("/stats");
        const tenants = await getData("/tenants");

        // Dashboard statistics
        document.getElementById("totalPropertiesCount").textContent = stats.total;
        document.getElementById("availablePropertiesCount").textContent = stats.available;
        document.getElementById("rentedPropertiesCount").textContent = stats.rented;
        document.getElementById("totalTenantsCount").textContent = stats.tenants;

        // Property cards
        displayProperties(properties);

        // Property summary
        const summary = document.querySelectorAll(".summary-row strong");

        if (summary.length >= 4) {
            summary[0].textContent = properties.filter(p =>
                ["House", "Apartment"].includes(p.type)
            ).length;

            summary[1].textContent = properties.filter(p =>
                ["Shop", "Office"].includes(p.type)
            ).length;

            summary[2].textContent = stats.available;
            summary[3].textContent = stats.rented;
        }

        // Tenant details
        const tenantBox = document.getElementById("tenantInfo");

        if (tenants.length === 0) {
            tenantBox.innerHTML = "<p>No tenants registered yet.</p>";
        } else {
            tenantBox.innerHTML = tenants.map(tenant => `
                <div>
                    <p><strong>Tenant Name:</strong> ${escapeHTML(tenant.tenantName)}</p>
                    <p><strong>Property ID:</strong> ${tenant.id}</p>
                    <p><strong>Property Type:</strong> ${escapeHTML(tenant.type)}</p>
                    <p><strong>Monthly Rent:</strong> PKR ${Number(tenant.rent).toLocaleString("en-PK")}</p>
                    <hr>
                </div>
            `).join("");
        }

    } catch (error) {
        console.error("Server connection error:", error);
    }
}

// ADD PROPERTY
document.getElementById("addPropertyForm").addEventListener("submit", async function(event) {
    event.preventDefault();

    try {
        const result = await sendData("/add", {
            id: document.getElementById("propertyId").value,
            type: document.getElementById("propertyType").value,
            location: document.getElementById("propertyLocation").value,
            rent: document.getElementById("propertyRent").value
        });

        alert(result.message);
        this.reset();
        await refreshData();

    } catch (error) {
        alert(error.message);
    }
});

// SEARCH PROPERTY
document.getElementById("searchPropertyForm").addEventListener("submit", async function(event) {
    event.preventDefault();

    const id = document.getElementById("searchPropertyId").value;

    try {
        const property = await getData("/search?id=" + encodeURIComponent(id));

        showMessage(
            "searchResultText",
            `Found: ${property.type} | ${property.location} | PKR ${property.rent} | ${property.status}`
        );

    } catch (error) {
        showMessage("searchResultText", error.message);
    }
});

// RENT PROPERTY
document.getElementById("rentPropertyForm").addEventListener("submit", async function(event) {
    event.preventDefault();

    try {
        const result = await sendData("/rent", {
            id: document.getElementById("rentPropertyId").value,
            tenantName: document.getElementById("tenantName").value
        });

        showMessage("rentResult", result.message);
        this.reset();
        await refreshData();

    } catch (error) {
        showMessage("rentResult", error.message);
    }
});

// RETURN PROPERTY
document.getElementById("returnPropertyForm").addEventListener("submit", async function(event) {
    event.preventDefault();

    try {
        const result = await sendData("/return", {
            id: document.getElementById("returnPropertyId").value
        });

        showMessage("returnResult", result.message);
        this.reset();
        await refreshData();

    } catch (error) {
        showMessage("returnResult", error.message);
    }
});

// Load records when website opens
refreshData();