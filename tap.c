/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * This file is part of SIS.
 *
 * SIS, SPARC/RISCV instruction simulator. Copyright (C) 2020 Jiri Gaisler
 *
 * Copyright (C) 2000 Lennert Buytenhek
 * Copyright (C) 2026 embedded brains GmbH & Co. KG
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 3 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program; if not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include "sis.h"
#ifdef __linux__
#include <sys/socket.h>
#include <sys/file.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/if_tun.h>
#include <linux/if_bridge.h>
#include <net/if_arp.h> /* for ARPHRD_ETHER */
#include <arpa/inet.h>
#include <poll.h>

#define POLLTIME 5000

static struct ifreq ifr;
static int fd, err, sockfd;
static char dev[64];
static int tun_fd, nread, br_socket_fd;
static int br_add_interface (const char *bridge, const char *dev);
static void sis_tap_poll (int32 arg);

/*
 * The device carries Ethernet frames without a packet information prefix.
 * The kernel selects the interface name and returns it in ifr.
 */
static int
tap_create (void)
{
  int tap;

  tap = open ("/dev/net/tun", O_RDWR);
  if (tap < 0)
    {
      printf ("Cannot open TUN/TAP dev\n");
      return tap;
    }

  memset (&ifr, 0, sizeof (ifr));
  ifr.ifr_flags = IFF_TAP | IFF_NO_PI;
  err = ioctl (tap, TUNSETIFF, &ifr);
  if (err < 0)
    {
      printf ("ERR: Could not ioctl tun: %s\n", strerror (errno));
      close (tap);
      return err;
    }

  snprintf (dev, sizeof (dev), "%s", ifr.ifr_name);
  return tap;
}

int
sis_tap_init (long unsigned emac)
{
  int i;
  long unsigned xmac, xmac2;
  if (fd)
    return 1;
  fd = tap_create ();
  if (fd < 0)
    return 0;

  sockfd = socket (PF_PACKET, SOCK_RAW, htons (ETH_P_ALL));

  ifr.ifr_flags = IFF_UP;
  if ((err = ioctl (sockfd, SIOCSIFFLAGS, (void *) &ifr)) < 0)
    {
      printf ("net: could not enable tun %s\n", strerror (errno));
      close (fd);
      close (sockfd);
      return 0;
    }

  ifr.ifr_hwaddr.sa_family = ARPHRD_ETHER;

  xmac = 0;
  for (i = 0; i < 6; i++)
    {
      xmac <<= 8;
      xmac |= (emac >> (i * 8)) & 0x0ff;
    }

  xmac2 = xmac;

  memcpy (ifr.ifr_hwaddr.sa_data, &xmac, 6);
  if (ioctl (sockfd, SIOCSIFHWADDR, &ifr) < 0)
    {
      printf ("net: hwaddr error\n");
      close (fd);
      close (sockfd);
      return 0;
    }

  if (ioctl (sockfd, SIOCGIFHWADDR, &ifr) < 0)
    {
      printf ("net: hwaddr error\n");
      close (fd);
      close (sockfd);
      return 0;
    }
  memcpy (&xmac, ifr.ifr_hwaddr.sa_data, 6);

  if (xmac != xmac2)
    {
      printf ("net: could not set hwaddr\n");
      close (fd);
      close (sockfd);
      return 0;
    }

  printf ("net: using %s, ether %lx", dev, emac);
  if (bridge[0])
    {
      if (br_add_interface (bridge, dev))
	{
	  printf ("ERR: Could not attach %s to bridge %s: %s\n", dev, bridge,
		  strerror (errno));
	  /*
	     close (fd);
	     close (sockfd);
	     return 0;
	   */
	}
      else
	printf (", bridge %s\n", bridge);
    }
  printf ("\n");
  tun_fd = fd;
  event (sis_tap_poll, 0, POLLTIME);
  return 1;
}

int
sis_tap_write (unsigned char *buffer, int len)
{
  int i, nwrite;
  nwrite = write (tun_fd, buffer, len);
  if (nread < 0)
    {
      perror ("Writing from interface");
      close (tun_fd);
      exit (1);
    }
  if (sis_verbose)
    {
      printf ("Write %d bytes to device %s\n", len, dev);
      for (i = 0; i < len; i++)
	printf ("%02x", buffer[i]);
      printf ("\n");
    }
}

static void
sis_tap_poll (int32 arg)
{
  struct pollfd fds[1];
  int ret;
  unsigned char buffer[1536];

  (void) arg;

  fds[0].fd = tun_fd;
  fds[0].events = POLLRDNORM;
  ret = poll (fds, 1, 0);

  if (ret > 0)
    {
      if (fds[0].revents & POLLRDNORM)
	{
	  nread = read (tun_fd, buffer, 1536);
	  if (nread < 0)
	    {
	      perror ("Reading from interface");
	      close (tun_fd);
	      exit (1);
	    }
	  greth_rxready (buffer, nread);
	}
    }
  event (sis_tap_poll, 0, POLLTIME);
}

/* Attach tap device to bridge */
/* Taken from bridge-utils-1.6 */
static int
br_add_interface (const char *bridge, const char *dev)
{
  struct ifreq ifr;
  int err;
  int ifindex = if_nametoindex (dev);

  if ((br_socket_fd = socket (AF_LOCAL, SOCK_STREAM, 0)) < 0)
    return ENODEV;
  if (ifindex == 0)
    return ENODEV;

  strncpy (ifr.ifr_name, bridge, IFNAMSIZ);
#ifdef SIOCBRADDIF
  ifr.ifr_ifindex = ifindex;
  err = ioctl (br_socket_fd, SIOCBRADDIF, &ifr);
#endif
  {
    unsigned long args[4] = { BRCTL_ADD_IF, ifindex, 0, 0 };

    ifr.ifr_data = (char *) args;
    err = ioctl (br_socket_fd, SIOCDEVPRIVATE, &ifr);
  }

  return err < 0 ? errno : 0;
}

#else

int
sis_tap_init (long unsigned emac)
{
  printf ("Error: networking not supported on this host\n");
}

int
sis_tap_write (unsigned char *buffer, int len)
{
  printf ("Error: networking not supported on this host\n");
}
#endif
