function ledControl(status){
    let xhr = new XMLHttpRequest();
    xhr.open("POST", "/", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    xhr.send("state=" + status);
    getLedStatus();
}
 function getLedStatus() {
    let xhr = new XMLHttpRequest();
    xhr.onreadystatechange = function() {
        if (xhr.readyState === 4 && xhr.status === 200) {
            let state = xhr.responseText.trim();
            let el = document.getElementById("state");

            console.log("Estado LED recebido:", state);
            
            if (state === "blink") {
                el.innerText = "Piscando";
                el.style.color = "yellow";
            }
            else if (state === "on") {
                el.innerText = "Ligado";
                el.style.color = "lime";
            }
            else {
                el.innerText = "Desligado";
                el.style.color = "red";
            }
        }
    };
    xhr.open("GET", "/state", true);
    xhr.send();
}

 function getSwitchStatus() {
    let xhr = new XMLHttpRequest();
    xhr.onreadystatechange = function() {
        if (xhr.readyState === 4 && xhr.status === 200) {
            let state = xhr.responseText.trim();
            let el = document.getElementById("switch-state");

            console.log("Estado Switch recebido:", state);
            
            if (state === "on") {
                el.innerText = "On";
                el.style.color = "lime";
            }
            else {
                el.innerText = "Off";
                el.style.color = "red";
            }
        }
    };
    xhr.open("GET", "/switch-state", true);
    xhr.send();
}

document.getElementById("On").addEventListener("click", function() {
    ledControl("on");
    });

document.getElementById("Off").addEventListener("click", function() {
        ledControl("off");
    });

document.getElementById("Blink").addEventListener("click", function() {
        ledControl("blink");
    });

document.getElementById("Toggle").addEventListener("click", function() {
        ledControl("toggle");
    });
getLedStatus();
setInterval(getSwitchStatus, 1000);
