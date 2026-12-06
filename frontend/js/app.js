const checkConnectionButton = document.getElementById("check-connection");
const connectionStatus = document.getElementById("connection-status");

checkConnectionButton.addEventListener("click", async () => {
    connectionStatus.textContent = "Checking connection...";
    checkConnectionButton.disabled = true;

    try {
        const response = await fetch("/api/health");
        if (!response.ok) {
            throw new Error(`Backend returned HTTP ${response.status}`);
        }

        const result = await response.json();
        connectionStatus.textContent = result.message;
    } catch (error) {
        connectionStatus.textContent = `Connection failed: ${error.message}`;
    } finally {
        checkConnectionButton.disabled = false;
    }
});
