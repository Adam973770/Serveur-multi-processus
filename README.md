# pdsplus-tp-mtc-ramjattan-numa
# Propriétaire du dépot :
- Adam RAMJATTAN
- Jonas NUMA

## Première étape : serveur multi-processus :
### Réalisation :
Le serveur peut se lancer et les clients peuvent se connecter et quitter le serveur sans qu'il n'y est de processus zombie.

### Commandes (Dans l'ordre):
- ```make all``` : pour compiler tout les fichiers
- ```./mtc_server -v 8080``` : pour lancer le seveur sur le port *8080*
- ```./mtc_client 127.0.0.1 8080 p1``` : dans un autre terminal, pour créer un client de pseudonyme *p1* sur le port *8080* sur l'adresse IPv4 *127.0.0.1* de l'ordinateur de la fac
- ```./mtc_client 127.0.0.1 8080 p2``` : dans un autre terminal, pour créer un client de pseudonyme *p1* sur le port *8080* sur l'adresse IPv4 *127.0.0.1* de l'ordinateur de la fac