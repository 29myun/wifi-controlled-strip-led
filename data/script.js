function setColor(color) {
    fetch(`/api/setColor?data=${color}`)
        .then(response => response.text())
        .then(result => console.log("Success:", result))
        .catch(error => console.error("Error:", error))
}