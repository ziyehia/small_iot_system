import serial


def envoyer(port, commande):
    port.write((commande + "\r\n").encode("ascii"))
    reponse = port.readline()
    if not reponse.endswith(b"\n"):
        return "Pas de réponse complète."
    return reponse.decode("ascii", errors="replace").strip()


def get_t(port):
    return envoyer(port, "GET_T")


def get_p(port):
    return envoyer(port, "GET_P")


def set_k(port, valeur):
    return envoyer(port, f"SET_K={valeur}")


def get_k(port):
    return envoyer(port, "GET_K")


def get_a(port):
    return envoyer(port, "GET_A")


if __name__ == "__main__":
    commandes = {"GET_T": get_t, "GET_P": get_p, "GET_K": get_k, "GET_A": get_a}

    with serial.Serial("/dev/serial0", 115200, timeout=1) as port:
        print("GET_T, GET_P, GET_K, GET_A, SET_K=1234 ou q")
        while True:
            commande = input("> ").strip()
            if commande == "q":
                break
            if commande.startswith("SET_K="):
                try:
                    valeur = int(commande.split("=", 1)[1])
                except ValueError:
                    print("Entre K en centièmes, par exemple SET_K=1234.")
                    continue
                print(set_k(port, valeur))
            elif commande in commandes:
                print(commandes[commande](port))
            else:
                print("Commande inconnue.")
