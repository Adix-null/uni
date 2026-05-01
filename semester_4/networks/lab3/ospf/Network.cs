using System.Collections.Concurrent;

namespace ospf
{
    class Network
    {
        public void AddRouter(string name)
        {
            if (routers.Any(r => r.Name == name))
            {
                Console.WriteLine($"Router with name {name} already exists.");
                return;
            }
            Router newRouter = new(name, this);
            new Thread(newRouter.Run).Start();
            routers.Add(newRouter);
        }

        public void RemoveRouter(string name)
        {
            Router? router = routers.FirstOrDefault(r => r.Name == name);
            if (router == null)
            {
                Console.WriteLine("Router not found.");
                return;
            }

            // Remove all links associated with router
            var linksToRemove = links.Where(l => l.r1 == router || l.r2 == router).ToList();
            foreach (var link in linksToRemove)
            {
                RemoveLink(link.r1.Name, link.port1);
            }
            routers.Remove(router);
        }

        public void AddLink(string routerName1, int port1, string routerName2, int port2, int costMs)
        {
            Router? r1 = routers.FirstOrDefault(r => r.Name == routerName1);
            Router? r2 = routers.FirstOrDefault(r => r.Name == routerName2);
            if (r1 == null)
            {
                Console.WriteLine("Router 1 not found.");
                return;
            }
            if (r2 == null)
            {
                Console.WriteLine("Router 2 not found.");
                return;
            }
            if (r1.ActivePorts.Contains(port1))
            {
                Console.WriteLine("Port 1 already occupied");
                return;
            }
            if (r2.ActivePorts.Contains(port2))
            {
                Console.WriteLine("Port 2 already occupied");
                return;
            }

            links.Add(new(r1, port1, r2, port2, costMs));
        }

        public void RemoveLink(string routerName, int port)
        {
            Link? link = links.FirstOrDefault(l =>
                (l.r1.Name == routerName && l.port1 == port) ||
                (l.r2.Name == routerName && l.port2 == port)
            );

            if (link == null)
            {
                Console.WriteLine("Link not found.");
                return;
            }

            link.r1.ActivePorts.Remove(link.port1);
            link.r2.ActivePorts.Remove(link.port2);
            links.Remove(link);
        }

        public void ChangeLinkCost(string routerName, int port, int newCost)
        {
            Link? link = links.FirstOrDefault(l =>
                (l.r1.Name == routerName && l.port1 == port) ||
                (l.r2.Name == routerName && l.port2 == port)
            );

            if (link == null)
            {
                Console.WriteLine("Link not found.");
                return;
            }
            link.costMs = newCost;
        }

        private void Forward(Router sender, int port, Packet packet)
        {
            var link = links.First(l =>
                (l.r1 == sender && l.port1 == port) ||
                (l.r2 == sender && l.port2 == port));

            Router target = link.r1 == sender ? link.r2 : link.r1;

            Task.Run(async () =>
            {
                await Task.Delay(link.costMs);
                target.Inbox.Add(packet);
            });
        }

        public void Monitor()
        {
            while (active)
            {
                var (sender, port, packet) = Medium.Take(); // blocks until something arrives
                Forward(sender, port, packet);
            }
        }

        public BlockingCollection<(Router sender, int port, Packet packet)> Medium = [];
        public List<Router> routers = [];
        public List<Link> links = [];
        public bool active = true;
    }
}
